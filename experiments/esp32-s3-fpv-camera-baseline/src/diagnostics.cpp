// Board timing, HTTP and the potentially blocking camera driver run separately.
#include <Arduino.h>
#include <WiFi.h>
#include <atomic>
#include <esp_http_server.h>
#include <esp_wifi.h>
#include "camera_config.h"
#include "diagnostic_run.h"
#include "wifi_settings.h"

namespace {
using namespace diagnostic;
std::atomic<Phase> phase{Waiting};
std::atomic<Worker> worker{Pending};
unsigned boot;
uint32_t phaseStart;
TaskHandle_t consumer;

void capture(void*) {
  ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
  const auto config = cameraConfig();
  const auto result = esp_camera_init(&config);
  auto* sensor = result == ESP_OK ? esp_camera_sensor_get() : nullptr;
  if (!sensor || sensor->id.PID != OV3660_PID) {
    Serial.printf("boot=%08x FAIL stage=camera init=%d pid=%04x\n",
                  boot, result, sensor ? sensor->id.PID : 0);
    worker = Error;
    vTaskDelete(nullptr);
    return;
  }
  worker = Ready;
  // Wait through the entire initialized phase without taking a frame.
  ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
  while (phase.load() == Active) {
    camera_fb_t* frame = esp_camera_fb_get();
    if (frame) esp_camera_fb_return(frame);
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
  if (httpd_start(&server, &options) != ESP_OK) return false;
  if (httpd_register_uri_handler(server, &page) != ESP_OK ||
      httpd_register_uri_handler(server, &probe) != ESP_OK ||
      xTaskCreatePinnedToCore(capture, "capture", 8192, nullptr, 1, &consumer, 1) != pdPASS ||
      httpd_register_uri_handler(server, &start) != ESP_OK) {
    httpd_stop(server);
    return false;
  }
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
  const Phase target = next(current, now - phaseStart, worker.load());
  if (target != current) {
    phase = target;
    if (target == Initializing || target == Active) xTaskNotifyGive(consumer);
    Serial.printf("boot=%08x ms=%u phase=%s previous=%s elapsed_ms=%u\n",
                  boot, now, name(target), name(current), current == Requested ? 0 : now - phaseStart);
    phaseStart = now;
  }
  delay(5);
}
