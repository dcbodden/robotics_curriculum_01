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
#endif
#include "diagnostic_run.h"
#include "wifi_settings.h"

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
                "max_gap_us=%u core0_ms=%u core1_ms=%u free_internal=%u largest_internal=%u\n",
                boot, now, name(current), now - phaseStart, w.elapsedMs,
                w.fresh, w.stale, w.errors, w.fps(), w.bytes, w.minBytes, w.maxBytes,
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

void capture(void*) {
  ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
#ifdef RESTART_TRIAL
  if (!initializeReferenceCamera()) {
    Serial.printf("boot=%08x FAIL stage=camera\n", boot);
#else
  const auto config = cameraConfig();
  const auto result = esp_camera_init(&config);
  auto* sensor = result == ESP_OK ? esp_camera_sensor_get() : nullptr;
  if (!sensor || sensor->id.PID != OV3660_PID) {
    Serial.printf("boot=%08x FAIL stage=camera init=%d pid=%04x\n",
                  boot, result, sensor ? sensor->id.PID : 0);
#endif
    worker = Error;
    vTaskDelete(nullptr);
    return;
  }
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
  while (phase.load() == Active) {
    const Sample sample = takeSample(esp_camera_fb_get(), esp_camera_fb_return);
    portENTER_CRITICAL(&metricsLock);
    if (phase.load() == Active) metrics.record(sample);
    portEXIT_CRITICAL(&metricsLock);
    delay(1);
  }
  worker = Stopped;
  vTaskDelete(nullptr);
}

esp_err_t statusPage(httpd_req_t* request) {
  char body[256];
  Phase current = phase.load();
  snprintf(body, sizeof(body), "<h1>Camera diagnostics</h1>boot=%08x phase=%s%s",
           boot, name(current), current == Waiting ?
           "<form method=post action=/start><button>Start test</button></form>" : "");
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
#ifdef RESTART_TRIAL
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
#ifdef RESTART_TRIAL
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
    if (!wifi_settings::error[0]) Serial.printf("boot=%08x FAIL stage=bench\n", boot);
  }
}

void loop() {
  using namespace diagnostic;
  const Phase current = phase.load();
  const uint32_t now = millis();
  const Phase target = next(current, now - phaseStart, worker.load(), paired);
  const bool measured = current == Off || current == Idle || current == Active;
  const bool due = measured && (now - phaseStart >= nextReport || target != current);
  if (due || target != current) {
    Window window;
    portENTER_CRITICAL(&metricsLock);
    const int64_t us = esp_timer_get_time();
    if (due) window = metrics.snapshot(now, us, current == Active);
    if (target != current) {
      phase = target;
      metrics.begin(now, us);
    }
    portEXIT_CRITICAL(&metricsLock);
    if (due) {
      report(current, now, window);
      // Anchor to phase start and never invent samples for missed deadlines.
      nextReport = ((now - phaseStart) / 1000 + 1) * 1000;
    }
  }
  if (target != current) {
    nextReport = 1000;
    if (target == Initializing || target == Holding || target == Active) xTaskNotifyGive(consumer);
    Serial.printf("boot=%08x ms=%u phase=%s previous=%s elapsed_ms=%u\n",
                  boot, now, name(target), name(current), current == Requested ? 0 : now - phaseStart);
    phaseStart = now;
  }
  delay(5);
}
