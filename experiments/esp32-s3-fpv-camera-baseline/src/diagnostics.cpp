// Board timing, HTTP and the potentially blocking camera driver run separately.
#include <Arduino.h>
#include <WiFi.h>
#include <atomic>
#include <esp_http_server.h>
#include <esp_wifi.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include "diagnostic_metrics.h"
#ifdef RESTART_TRIAL
#include "reference/camera_setup.h"
#include "restart_trial.h"
// Private hooks in the pinned camera driver, confined to this target.
extern "C" void cam_stop(void);
extern "C" void cam_start(void);
#else
#include "camera_config.h"
#ifdef MEMORY_TRIAL
#include <soc/soc_memory_types.h>
#endif
#endif
#include "diagnostic_run.h"
#include "wifi_settings.h"
#ifdef SENSOR_TRIAL
#include "sensor_bench.h"
extern "C" void cam_start(void);
#endif
#ifdef LINK_TRIAL
#include "link_trial.h"
extern "C" void cam_stop(void);
constexpr bool pauseAfterCapture = true;
#else
constexpr bool pauseAfterCapture = false;
#endif

namespace {
using namespace diagnostic;
std::atomic<Phase> phase{Waiting};
std::atomic<Worker> worker{Pending};
unsigned boot;
uint32_t phaseStart;
TaskHandle_t consumer;
portMUX_TYPE metricsLock = portMUX_INITIALIZER_UNLOCKED;
Metrics metrics;
uint32_t nextReport;

void measureWake(void*) {
  const unsigned core = xPortGetCoreID();
  uint32_t previous = millis();
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(10));
    const uint32_t now = millis();
    portENTER_CRITICAL(&metricsLock);
    metrics.wake(core, now - previous);
    portEXIT_CRITICAL(&metricsLock);
    previous = now;
  }
}

void report(Phase current, uint32_t now, const Window& w) {
  constexpr uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  Serial.printf("boot=%08x ms=%u phase=%s elapsed_ms=%u window_ms=%u "
                "fresh=%u stale=%u errors=%u fps=%.2f jpeg_bytes=%u min_bytes=%u max_bytes=%u "
#ifdef LIGHT_TRIAL
                "intervals=%u interval_sum_us=%u min_interval_us=%u max_interval_us=%u "
#endif
                "max_gap_us=%u core0_ms=%u core1_ms=%u free_internal=%u largest_internal=%u\n",
                boot, now, name(current), now - phaseStart, w.elapsedMs,
                w.fresh, w.stale, w.errors, w.fps(), w.bytes, w.minBytes, w.maxBytes,
#ifdef LIGHT_TRIAL
                w.intervals, w.intervalSumUs, w.minIntervalUs, w.maxIntervalUs,
#endif
                w.maxGapUs, w.wakeMs[0], w.wakeMs[1],
                heap_caps_get_free_size(caps), heap_caps_get_largest_free_block(caps));
}

#ifdef RESTART_TRIAL
constexpr bool paired = true;
bool restartCapture;
struct TrialCamera {
  camera_fb_t* get() { return esp_camera_fb_get(); }
  void give(camera_fb_t* frame) { esp_camera_fb_return(frame); }
  void stop() { cam_stop(); }
  void start() { cam_start(); }
  uint32_t now() { return millis(); }
  void waitUntil(uint32_t start, uint32_t offset) {
    while (now() - start < offset) delay(1);
  }
};
#else
constexpr bool paired = false;
#endif

#ifdef MEMORY_TRIAL
camera_config_t config = cameraConfig();
const char* arm;

void logHeap(const char* stage) {
  const auto internal = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  Serial.printf("boot=%08x heap=%s internal_free=%u internal_largest=%u psram_free=%u dma_largest=%u\n",
                boot, stage, heap_caps_get_free_size(internal), heap_caps_get_largest_free_block(internal),
                heap_caps_get_free_size(MALLOC_CAP_SPIRAM), heap_caps_get_largest_free_block(MALLOC_CAP_DMA));
}
#endif

#ifdef SENSOR_TRIAL
bool armB;

bool captureWindow(Phase expected) {
  // Exclude queued frames, including any produced before the wake boundary.
  sensor_trial::Progress progress(esp_timer_get_time());
  const int before = sensor_trial::pulses();
  while (phase.load() == expected) {
    auto sample = sensor_trial::jpegSample(esp_camera_fb_get(), esp_camera_fb_return,
        PIXFORMAT_JPEG, [&](const camera_fb_t& frame) {
          return progress.fresh >= 2 || sensor_trial::decode(frame);
        });
    const auto now = esp_timer_get_time();
    if (sample.timestampUs > now) sample.bytes = 0;
    portENTER_CRITICAL(&metricsLock);
    if (phase.load() == expected) {
      metrics.record(sample);
      progress.observe(sample, now);
    }
    portEXIT_CRITICAL(&metricsLock);
    delay(1);
  }
  // No frame is outstanding. Keep XCLK and the sensor configuration intact.
  cam_stop();
  const int after = sensor_trial::pulses();
  Serial.printf("boot=%08x ms=%u window=%s fresh_jpeg=%u last_us=%lld vsync_start=%d vsync_end=%d\n",
                boot, millis(), name(expected), progress.fresh, progress.lastUs, before, after);
  return progress.verified(before, after);
}

bool sensorRun(sensor_trial::Device& device) {
  if (!captureWindow(Active) || phase != Draining) return false;
  if (!sensor_trial::transition(device, armB, true)) return false;
  const int before = sensor_trial::pulses();
  if (before < 2 || phase != Draining) return false;
  worker = Parked;
  if (!ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(durationMs + workerTimeoutMs))) return false;
  const int after = sensor_trial::pulses();
  const bool verified = sensor_trial::pauseVerified(armB, before, after);
  Serial.printf("boot=%08x ms=%u window=paused vsync_start=%d vsync_end=%d output_verified=%d\n",
                boot, millis(), before, after, verified);
  // Attempt the normal wake even if VSYNC evidence is missing.
  if (!sensor_trial::transition(device, armB, false) || phase != Waking) return false;
  cam_start();
  worker = Awake;
  if (!ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(workerTimeoutMs))) return false;
  return captureWindow(Recovery) && phase == Finishing && verified;
}
#endif

void capture(void*) {
  ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
#ifdef RESTART_TRIAL
  if (!initializeReferenceCamera()) {
    Serial.printf("boot=%08x FAIL stage=camera\n", boot);
#else
#ifdef MEMORY_TRIAL
  logHeap("before");
#else
  const auto config = cameraConfig();
#endif
  const auto result = esp_camera_init(&config);
#ifdef MEMORY_TRIAL
  logHeap("after");
  Serial.printf("boot=%08x init_result=%s\n", boot, esp_err_to_name(result));
  bool reported = false;
#endif
  auto* sensor = result == ESP_OK ? esp_camera_sensor_get() : nullptr;
  if (!sensor || sensor->id.PID != OV3660_PID) {
    Serial.printf("boot=%08x FAIL stage=camera init=%d pid=%04x\n",
                  boot, result, sensor ? sensor->id.PID : 0);
#endif
    worker = Error;
    vTaskDelete(nullptr);
    return;
  }
#ifdef LINK_TRIAL
  link_trial::camera = xTaskGetHandle("cam_task");
  Serial.printf("boot=%08x camera_found=%d\n", boot, !!link_trial::camera.load());
#endif
#ifdef SENSOR_TRIAL
  sensor_trial::Device device{sensor, boot};
  if (!device.available() || device.read() != sensor_trial::awake ||
      !sensor_trial::startCounter(config.pin_vsync)) {
    Serial.printf("boot=%08x FAIL stage=sensor_control\n", boot);
    worker = Error;
    vTaskDelete(nullptr);
    return;
  }
#endif
  worker = Ready;
  // Wait through the entire initialized phase without taking a frame.
  ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
#ifdef RESTART_TRIAL
  TrialCamera camera;
  uint32_t heldMs = 0;
  if (!compareRestart(camera, restartCapture, heldMs)) {
    Serial.printf("boot=%08x FAIL stage=hold\n", boot);
    worker = Error;
    vTaskDelete(nullptr);
    return;
  }
  Serial.printf("boot=%08x arm=%s held_ms=%u buffers=released\n", boot,
                restartCapture ? "restart" : "control", heldMs);
  worker = Released;
  ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
#endif
#ifdef SENSOR_TRIAL
  worker = sensorRun(device) ? Stopped : Error;
#else
  while (phase.load() == Active) {
    auto* frame = esp_camera_fb_get();
    Sample sample;
#ifdef MEMORY_TRIAL
    if (!reported && frame && frame->buf && frame->len) {
      const bool external = esp_ptr_external_ram(frame->buf);
      const bool internal = esp_ptr_in_dram(frame->buf);
      const unsigned width = frame->width, height = frame->height;
      const bool vga = config.frame_size == FRAMESIZE_VGA;
      const bool valid = width == (vga ? 640 : 320) && height == (vga ? 480 : 240) &&
                         (config.fb_location == CAMERA_FB_IN_PSRAM ? external : internal);
      sample = takeSample(frame, esp_camera_fb_return);
      Serial.printf("boot=%08x observed=%ux%u location=%s%s\n", boot, width, height,
                    external ? "psram" : internal ? "dram" : "unknown", valid ? "" : " FAIL stage=frame");
      if (!valid) {
        worker = Error;
        vTaskDelete(nullptr);
        return;
      }
      reported = true;
    } else
#endif
    {
      sample = takeSample(frame, esp_camera_fb_return);
    }
    portENTER_CRITICAL(&metricsLock);
    if (phase.load() == Active) metrics.record(sample);
    portEXIT_CRITICAL(&metricsLock);
    delay(1);
  }
#ifdef LINK_TRIAL
  // The consumer has returned every frame. Keep sensor and Wi-Fi initialized.
  cam_stop();
  Serial.printf("boot=%08x capture=stopped\n", boot);
#endif
  worker = Stopped;
#endif
  vTaskDelete(nullptr);
}

esp_err_t statusPage(httpd_req_t* request) {
  char body[256];
  Phase current = phase.load();
  snprintf(body, sizeof(body), "<h1>Camera diagnostics</h1>boot=%08x phase=%s%s",
           boot, name(current), current == Waiting ?
           "<form method=post action=/start><button>Start test</button></form>" : "");
#ifdef LINK_TRIAL
#ifdef SENSOR_TRIAL
  strlcat(body, armB ? " sensor_trial=B" : " sensor_trial=A", sizeof(body));
#endif
  if (current == Waiting) strlcat(body, " link_trial=1", sizeof(body));
#endif
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
  return httpd_resp_sendstr(request, body);
}

esp_err_t startRun(httpd_req_t* request) {
  Phase expected = Waiting;
  if (WiFi.softAPgetStationNum() != 1 || !phase.compare_exchange_strong(expected, Requested)) {
    httpd_resp_set_status(request, "409 Conflict");
    return httpd_resp_sendstr(request, "Start requires one client and a fresh boot.");
  }
  return httpd_resp_sendstr(request, "Started. Open / for status.");
}

bool startBench() {
  if (!psramFound()) return false;
#ifdef SENSOR_TRIAL
  for (;;) {
    Serial.printf("boot=%08x select=A|B\n", boot);
    String command = Serial.readStringUntil('\n');
    command.trim();
    if (command == "A" || command == "B") {
      armB = command == "B";
      break;
    }
  }
  Serial.printf("boot=%08x arm=%c settle_ms=%u vsync_gpio=%d\n", boot,
                armB ? 'B' : 'A', sensor_trial::settleMs, cameraConfig().pin_vsync);
#endif
#ifdef MEMORY_TRIAL
  // All profiles start from the same direct VGA control on a fresh boot.
  constexpr const char* choices[] = {"vga-psram", "qvga-psram", "qvga-dram",
                                     "qvga-16mhz", "vga-jpeg15", "vga-jpeg20"};
  while (!arm) {
    Serial.printf("boot=%08x select=", boot);
    for (auto choice : choices) Serial.printf("%s%s", choice == choices[0] ? "" : "|", choice);
    Serial.println();
    String command = Serial.readStringUntil('\n');
    command.trim();
    for (auto choice : choices)
      if (command == choice) arm = choice;
  }
  if (!strncmp(arm, "qvga-", 5)) config.frame_size = FRAMESIZE_QVGA;
  if (!strcmp(arm, "qvga-dram")) config.fb_location = CAMERA_FB_IN_DRAM;
  if (!strcmp(arm, "qvga-16mhz")) config.xclk_freq_hz = 16000000;
  if (!strcmp(arm, "vga-jpeg15")) config.jpeg_quality = 15;
  if (!strcmp(arm, "vga-jpeg20")) config.jpeg_quality = 20;
#elif defined(RESTART_TRIAL)
  // Select one immutable arm before advertising the AP. No NVS state.
  for (;;) {
    Serial.printf("boot=%08x select=control|restart\n", boot);
    String command = Serial.readStringUntil('\n');
    command.trim();
    if (command == "control" || command == "restart") {
      restartCapture = command == "restart";
      break;
    }
  }
#endif
  WiFi.persistent(false);
  wifi_config_t ap = {};
  if (!WiFi.softAP(wifi_settings::ssid, wifi_settings::passphrase, 1, false, 1) ||
      WiFi.getMode() != WIFI_AP || esp_wifi_get_config(WIFI_IF_AP, &ap) != ESP_OK ||
      ap.ap.authmode != WIFI_AUTH_WPA2_PSK || ap.ap.pairwise_cipher != WIFI_CIPHER_TYPE_CCMP ||
      ap.ap.channel != 1 || ap.ap.max_connection != 1 ||
      WiFi.softAPIP() != IPAddress(192,168,4,1)) return false;

#ifdef LINK_TRIAL
  if (!link_trial::start(boot)) return false;
#endif
  httpd_handle_t server = nullptr;
  httpd_config_t options = HTTPD_DEFAULT_CONFIG();
  httpd_uri_t page = {"/", HTTP_GET, statusPage, nullptr};
  httpd_uri_t probe = {"/probe", HTTP_GET, statusPage, nullptr};
  httpd_uri_t start = {"/start", HTTP_POST, startRun, nullptr};
  for (int core = 0; core < 2; ++core) {
    if (xTaskCreatePinnedToCore(measureWake, "wake", 2048, nullptr, 1, nullptr, core) != pdPASS)
      return false;
  }
  if (httpd_start(&server, &options) != ESP_OK) return false;
  if (httpd_register_uri_handler(server, &page) != ESP_OK ||
      httpd_register_uri_handler(server, &probe) != ESP_OK ||
      xTaskCreatePinnedToCore(capture, "capture", 8192, nullptr, 1, &consumer, 1) != pdPASS ||
      httpd_register_uri_handler(server, &start) != ESP_OK) {
    httpd_stop(server);
    return false;
  }
#ifdef MEMORY_TRIAL
  Serial.printf("boot=%08x arm=%s jpeg=%s quality=%d xclk_hz=%d buffers=%u memory=%s grab=when_empty dma_max=%u\n",
                boot, arm, config.frame_size == FRAMESIZE_VGA ? "640x480" : "320x240",
                config.jpeg_quality, config.xclk_freq_hz, config.fb_count,
                config.fb_location == CAMERA_FB_IN_PSRAM ? "psram" : "dram", CONFIG_CAMERA_DMA_BUFFER_SIZE_MAX);
#elif defined(RESTART_TRIAL)
  Serial.printf("boot=%08x arm=%s hold_target_ms=%u jpeg=640x480 quality=10 xclk_hz=%u buffers=2 memory=psram grab=latest\n",
                boot, restartCapture ? "restart" : "control", holdMs, REFERENCE_XCLK_HZ);
#else
  Serial.printf("boot=%08x jpeg=640x480 quality=12 xclk_hz=20000000 buffers=1 memory=psram grab=when_empty\n", boot);
#endif
  Serial.printf("boot=%08x phase=waiting channel=1 auth=WPA2 stations_max=1 url=http://192.168.4.1/\n", boot);
  return true;
}
}  // namespace

void setup() {
  Serial.begin(115200);
  boot = esp_random();
  if (!diagnostic::startup(Serial, boot, wifi_settings::error, startBench)) {
    WiFi.mode(WIFI_OFF);
    phase = diagnostic::Failed;
#ifdef SENSOR_TRIAL
    Serial.printf("boot=%08x result=inconclusive stage=startup\n", boot);
#endif
    if (!wifi_settings::error[0]) Serial.printf("boot=%08x FAIL stage=bench\n", boot);
  }
}

void loop() {
  using namespace diagnostic;
  const Phase current = phase.load();
  const uint32_t now = millis();
#ifdef SENSOR_TRIAL
  const Phase target = sensor_trial::advance(current, now - phaseStart, worker.load());
#else
  const Phase target = next(current, now - phaseStart, worker.load(), paired, pauseAfterCapture);
#endif
  const bool capturing = current == Active || current == Recovery;
  const bool measured = current == Off || current == Idle || capturing || current == Paused;
  const bool due = measured && (now - phaseStart >= nextReport || target != current);
  if (due || target != current) {
    Window window;
    portENTER_CRITICAL(&metricsLock);
    const int64_t us = esp_timer_get_time();
    if (due) window = metrics.snapshot(now, us, capturing);
    if (target != current) {
      phase = target;
      metrics.begin(now, us);
    }
    portEXIT_CRITICAL(&metricsLock);
#ifdef LINK_TRIAL
    link_trial::snapshot(boot, now, name(current), due);
#endif
    if (due) {
      report(current, now, window);
      // Anchor to phase start and never invent samples for missed deadlines.
      nextReport = ((now - phaseStart) / 1000 + 1) * 1000;
    }
  }
  if (target != current) {
    nextReport = 1000;
#ifdef SENSOR_TRIAL
    if (target == Waking || target == Recovery) xTaskNotifyGive(consumer);
    if (target == Failed || target == Done)
      Serial.printf("boot=%08x arm=%c result=%s stage=%s\n", boot, armB ? 'B' : 'A',
                    target == Failed ? "inconclusive" : "recovered", name(current));
#endif
    if (target == Initializing || target == Holding || target == Active) xTaskNotifyGive(consumer);
    Serial.printf("boot=%08x ms=%u phase=%s previous=%s elapsed_ms=%u\n",
                  boot, now, name(target), name(current), current == Requested ? 0 : now - phaseStart);
    phaseStart = now;
  }
  delay(5);
}
