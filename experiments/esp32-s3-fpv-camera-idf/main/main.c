#include <stdio.h>
#include "esp_app_desc.h"
#include "esp_camera.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_memory_utils.h"
#include "esp_psram.h"
#include "esp_random.h"
#include "esp_system.h"
#include "jpeg_decoder.h"
#include "bringup.h"
#include "network.h"
#include <fcntl.h>
#include <unistd.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

int board_flash_size(uint32_t *bytes)
{
    return esp_flash_get_physical_size(esp_flash_default_chip, bytes);
}

size_t board_psram_size(void)
{
    return esp_psram_is_initialized() ? esp_psram_get_size() : 0;
}

int board_camera_init(void)
{
    // Same GOOUUU v1.5 wiring and capture profile as the Arduino controls.
    const camera_config_t config = {
        .pin_pwdn = -1, .pin_reset = -1, .pin_xclk = 15,
        .pin_sccb_sda = 4, .pin_sccb_scl = 5,
        .pin_d0 = 11, .pin_d1 = 9, .pin_d2 = 8, .pin_d3 = 10,
        .pin_d4 = 12, .pin_d5 = 18, .pin_d6 = 17, .pin_d7 = 16,
        .pin_vsync = 6, .pin_href = 7, .pin_pclk = 13,
        .xclk_freq_hz = 20000000,
        .ledc_timer = LEDC_TIMER_0, .ledc_channel = LEDC_CHANNEL_0,
        .pixel_format = PIXFORMAT_JPEG, .frame_size = FRAMESIZE_VGA,
        .jpeg_quality = 12, .fb_count = 1,
        .fb_location = CAMERA_FB_IN_PSRAM, .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
    };
    return esp_camera_init(&config);
}

unsigned board_sensor_pid(void)
{
    const sensor_t *sensor = esp_camera_sensor_get();
    return sensor ? sensor->id.PID : 0;
}

probe_frame_t board_acquire(void)
{
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return (probe_frame_t){0};
    return (probe_frame_t){
        .handle = fb, .data = fb->buf, .length = fb->len,
        .width = fb->width, .height = fb->height,
        .timestamp_us = (int64_t)fb->timestamp.tv_sec * 1000000 + fb->timestamp.tv_usec,
        .jpeg = fb->format == PIXFORMAT_JPEG,
        .external = fb->buf && esp_ptr_external_ram(fb->buf),
    };
}

int board_decode(const probe_frame_t *frame, decoded_image_t *image)
{
    // One full decode on this boot only. Never allocate the image on the stack.
    uint8_t *pixels = heap_caps_malloc(RGB565_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!pixels) return ESP_ERR_NO_MEM;
    esp_jpeg_image_cfg_t cfg = {
        .indata = frame->data, .indata_size = frame->length,
        .outbuf = pixels, .outbuf_size = RGB565_BYTES,
        .out_format = JPEG_IMAGE_FORMAT_RGB565, .out_scale = JPEG_IMAGE_SCALE_0,
    };
    esp_jpeg_image_output_t out = {0};
    esp_err_t rc = esp_jpeg_decode(&cfg, &out);
    heap_caps_free(pixels);
    if (rc == ESP_OK) *image = (decoded_image_t){out.width, out.height, out.output_len};
    return rc;
}

void board_return(void *handle)
{
    esp_camera_fb_return(handle);
}

int board_camera_stop(void)
{
    return esp_camera_deinit();
}

static unsigned boot, channel;
static bool wifi_first;

static void start_network(const wifi_credentials_t *settings)
{
    if (channel == 11 && !wifi_first && !viewer_camera_ready(boot)) return;
    if (!start_camera_network(boot, channel, settings) && channel == 11 && !wifi_first)
        printf("boot=%08x camera_stop_rc=%d\n", boot, board_camera_stop());
}

static int select_mode(void)
{
    int selected = 'w';
    const int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    if (flags < 0 || fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK) < 0) return selected;
    puts("select=d|v|w|c timeout_ms=5000 default=w");
    TickType_t start = xTaskGetTickCount();
    while (xTaskGetTickCount() - start < pdMS_TO_TICKS(5000)) {
        unsigned char key;
        if (read(STDIN_FILENO, &key, 1) == 1 && (channel_for_key(key) || key == 'c')) {
            selected = key;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    fcntl(STDIN_FILENO, F_SETFL, flags);
    return selected;
}

void app_main(void)
{
    const esp_app_desc_t *app = esp_app_get_description();
    boot = esp_random();
    printf("firmware=%s version=%s idf=%s boot=%08x reset_reason=%d\n",
           app->project_name, app->version, app->idf_ver, boot, (int)esp_reset_reason());
    int mode = select_mode();
    channel = channel_for_key(mode);
    wifi_first = mode == 'w';
    if (channel) {
        printf("boot=%08x mode=%s requested_channel=%u camera=off\n", boot, channel == 1 ? "diagnostic" : (wifi_first ? "wifi_first" : "viewer"), channel);
        with_wifi_credentials(start_network);
    } else {
        printf("boot=%08x mode=bringup radio=off\n", boot);
        camera_bringup(boot, false);
    }
}
