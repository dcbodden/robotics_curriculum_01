#include "diagnostic_idf.h"
#include "diagnostic.h"
#include "bringup.h"
#include <stdatomic.h>
#include <stdio.h>
#include "esp_camera.h"
#include "esp_freertos_hooks.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/gdma_channel.h"
#include "soc/gdma_struct.h"
#include "soc/lcd_cam_struct.h"

// Private hook in esp32-camera 2.1.4. Its absence must not imply a pause.
extern void cam_stop(void) __attribute__((weak));

static unsigned boot;
static run_t run;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static TaskHandle_t consumer, idle[2], wifi, tcpip;
static _Atomic(TaskHandle_t) camera;
static atomic_uint disconnects;
enum { T_IDLE, T_WIFI, T_TCP, T_CAM, T_OTHER, SLOTS };
static atomic_uint ticks[2][SLOTS];

static void IRAM_ATTR tick(void)
{
    unsigned core = xPortGetCoreID();
    TaskHandle_t task = xTaskGetCurrentTaskHandle();
    unsigned slot = task == idle[core] ? T_IDLE : task == wifi ? T_WIFI :
                    task == tcpip ? T_TCP : task == atomic_load_explicit(&camera, memory_order_relaxed)
                    ? T_CAM : T_OTHER;
    // Each core is the sole writer of its own counters.
    atomic_uint *count = &ticks[core][slot];
    atomic_store_explicit(count, atomic_load_explicit(count, memory_order_relaxed) + 1,
                          memory_order_relaxed);
}

static void disconnected(void *ctx, esp_event_base_t base, int32_t id, void *data)
{
    ++disconnects;
}

static phase_t current(void)
{
    portENTER_CRITICAL(&lock);
    phase_t phase = run.phase;
    portEXIT_CRITICAL(&lock);
    return phase;
}

static void wake_probe(void *arg)
{
    unsigned core = xPortGetCoreID();
    int64_t previous = esp_timer_get_time();
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(10));
        int64_t now = esp_timer_get_time();
        unsigned gap = (now - previous) / 1000;
        previous = now;
        portENTER_CRITICAL(&lock);
        if (gap > run.counts.wake_ms[core]) run.counts.wake_ms[core] = gap;
        portEXIT_CRITICAL(&lock);
    }
}

static void worker_state(worker_t state)
{
    portENTER_CRITICAL(&lock);
    run.worker = state;
    portEXIT_CRITICAL(&lock);
}

// S3 ll_cam_stop disables EOF and requests GDMA stop. Also require the
// VSYNC interrupt disabled and exactly one matching, parked RX channel.
static bool parked(void)
{
    if (LCD_CAM.lc_dma_int_ena.cam_vsync_int_ena) return false;
    unsigned matches = 0;
    for (unsigned i = 0; i < sizeof(GDMA.channel) / sizeof(GDMA.channel[0]); ++i) {
        if (GDMA.channel[i].in.peri_sel.sel != SOC_GDMA_TRIG_PERIPH_CAM0) continue;
        ++matches;
        if (GDMA.channel[i].in.int_ena.in_suc_eof || !GDMA.channel[i].in.link.park)
            return false;
    }
    return matches == 1;
}

static bool verify_stop(void)
{
    vTaskDelay(pdMS_TO_TICKS(10));
    return parked();
}

static void capture(void *arg)
{
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    int rc = board_camera_init();
    unsigned pid = rc ? 0 : board_sensor_pid();
    camera = xTaskGetHandle("cam_task");
    printf("boot=%08x camera_found=%d init_rc=%d sensor_pid=0x%04x\n", boot, camera != NULL, rc, pid);
    if (rc || pid != OV3660_PID || current() != INITIALIZING) {
        worker_state(ERROR_CAMERA);
        vTaskDelete(NULL);
        return;
    }
    worker_state(READY);
    // Do not dequeue even the first queued JPEG until the idle window ends.
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    while (current() == ACTIVE) {
        camera_fb_t *fb = esp_camera_fb_get();
        int64_t stamp = fb ? (int64_t)fb->timestamp.tv_sec * 1000000 + fb->timestamp.tv_usec : 0;
        unsigned bytes = fb && fb->buf ? fb->len : 0;
        sample_t sample = release_sample(fb, stamp, bytes, board_return);
        portENTER_CRITICAL(&lock);
        record_sample(&run, sample, esp_timer_get_time());
        portEXIT_CRITICAL(&lock);
        vTaskDelay(1);
    }
    // A get that finished during drain has returned its buffer by this point.
    if (current() == DRAINING) {
        worker_t result = stop_receiver(cam_stop, verify_stop);
        printf("boot=%08x %s\n", boot, pause_status(result));
        worker_state(result);
    }
    vTaskDelete(NULL);
}

static void report_link(unsigned ms, const snapshot_t *s)
{
    static unsigned previous[2][SLOTS];
    unsigned delta[2][SLOTS];
    for (int c = 0; c < 2; ++c) {
        for (int i = 0; i < SLOTS; ++i) {
            unsigned now = atomic_load_explicit(&ticks[c][i], memory_order_relaxed);
            delta[c][i] = now - previous[c][i];
            previous[c][i] = now;
        }
    }
    if (!s->report) return;
    wifi_sta_list_t list = {0};
    bool ok = esp_wifi_ap_get_sta_list(&list) == ESP_OK;
    printf("boot=%08x ms=%u phase=%s stations=%d rssi=%d disconnects=%u "
           "ticks0=%u,%u,%u,%u,%u ticks1=%u,%u,%u,%u,%u\n",
           boot, ms, phase_name(s->previous), ok ? list.num : -1,
           ok && list.num == 1 ? list.sta[0].rssi : 0, atomic_load(&disconnects),
           delta[0][0], delta[0][1], delta[0][2], delta[0][3], delta[0][4],
           delta[1][0], delta[1][1], delta[1][2], delta[1][3], delta[1][4]);
}

static void report_counts(unsigned ms, const snapshot_t *s)
{
    const counts_t *c = &s->counts;
    unsigned caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    printf("boot=%08x ms=%u phase=%s elapsed_ms=%u window_ms=%u "
           "fresh=%u stale=%u errors=%u fps=%.2f jpeg_bytes=%u min_bytes=%u max_bytes=%u "
           "max_gap_us=%u core0_ms=%u core1_ms=%u free_internal=%zu largest_internal=%zu\n",
           boot, ms, phase_name(s->previous), s->elapsed_ms, s->window_ms,
           c->fresh, c->stale, c->errors, s->window_ms ? c->fresh * 1000.0 / s->window_ms : 0,
           c->bytes, c->min_bytes, c->max_bytes, c->max_gap_us, c->wake_ms[0], c->wake_ms[1],
           heap_caps_get_free_size(caps), heap_caps_get_largest_free_block(caps));
}

static void timer_task(void *arg)
{
    for (;;) {
        if (current() == PAUSED && !parked()) worker_state(UNAVAILABLE);
        portENTER_CRITICAL(&lock);
        int64_t now = esp_timer_get_time();
        snapshot_t s = advance(&run, now);
        portEXIT_CRITICAL(&lock);
        unsigned ms = now / 1000;
        if (s.report || s.previous != s.current) report_link(ms, &s);
        if (s.report) report_counts(ms, &s);
        if (s.previous != s.current) {
            if (s.current == INITIALIZING || s.current == ACTIVE) xTaskNotifyGive(consumer);
            if (s.current == FAILED)
                printf("boot=%08x FAIL stage=%s%s\n", boot, phase_name(s.previous),
                       s.previous == PAUSED ? " pause=unavailable" : "");
            printf("boot=%08x ms=%u phase=%s previous=%s elapsed_ms=%u\n",
                   boot, ms, phase_name(s.current), phase_name(s.previous), s.elapsed_ms);
            if (s.current == DONE || s.current == FAILED) break;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    vTaskDelete(NULL);
}

static esp_err_t probe(httpd_req_t *req)
{
    char body[256];
    int size = probe_body(body, sizeof(body), boot, current());
    if (size < 0 || (size_t)size >= sizeof(body)) return ESP_FAIL;
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, body, size);
}

static esp_err_t start(httpd_req_t *req)
{
    wifi_sta_list_t list = {0};
    bool eligible = !req->content_len && esp_wifi_ap_get_sta_list(&list) == ESP_OK;
    portENTER_CRITICAL(&lock);
    bool accepted = eligible && accept_start(&run, list.num);
    portEXIT_CRITICAL(&lock);
    if (!accepted) {
        httpd_resp_set_status(req, "409 Conflict");
        return httpd_resp_sendstr(req, "Start requires one client and a fresh boot.");
    }
    // Start the board clock before sending anything to the requesting socket.
    if (xTaskCreatePinnedToCore(timer_task, "diag_timer", 6144, NULL, 2, NULL, 1) != pdPASS) {
        portENTER_CRITICAL(&lock);
        run.phase = FAILED;
        portEXIT_CRITICAL(&lock);
        printf("boot=%08x FAIL stage=timer phase=failed\n", boot);
        return httpd_resp_send_500(req);
    }
    return httpd_resp_sendstr(req, "Started. Open / for status.");
}

esp_err_t diagnostic_routes(httpd_handle_t server, unsigned id)
{
    boot = id;
    wifi = xTaskGetHandle("wifi");
    tcpip = xTaskGetHandle("tiT");
    for (int c = 0; c < 2; ++c) {
        idle[c] = xTaskGetIdleTaskHandleForCore(c);
        if (esp_register_freertos_tick_hook_for_cpu(tick, c) != ESP_OK ||
            xTaskCreatePinnedToCore(wake_probe, "wake", 2048, NULL, 1, NULL, c) != pdPASS)
            return ESP_FAIL;
    }
    if (esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_AP_STADISCONNECTED,
                                   disconnected, NULL) != ESP_OK ||
        xTaskCreatePinnedToCore(capture, "capture", 8192, NULL, 1, &consumer, 1) != pdPASS)
        return ESP_FAIL;
    printf("boot=%08x sample_hz=%u wifi_found=%d tcpip_found=%d\n",
           boot, (unsigned)configTICK_RATE_HZ, !!wifi, !!tcpip);
    printf("boot=%08x jpeg=640x480 quality=12 xclk_hz=20000000 buffers=1 memory=psram grab=when_empty\n", boot);
    printf("boot=%08x phase=waiting channel=1 auth=WPA2 stations_max=1 url=http://192.168.4.1/\n", boot);
    const httpd_uri_t routes[] = {
        {.uri = "/", .method = HTTP_GET, .handler = probe},
        {.uri = "/probe", .method = HTTP_GET, .handler = probe},
        {.uri = "/start", .method = HTTP_POST, .handler = start},
    };
    for (unsigned i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) {
        esp_err_t rc = httpd_register_uri_handler(server, &routes[i]);
        if (rc != ESP_OK) return rc;
    }
    return ESP_OK;
}
