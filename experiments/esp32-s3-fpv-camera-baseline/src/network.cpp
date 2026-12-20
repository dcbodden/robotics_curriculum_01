#include <Arduino.h>
#include <esp_event.h>
#include <esp_http_server.h>
#include <esp_netif.h>
#include <esp_wifi.h>
#include "network.h"
#include "wifi_settings.h"

namespace {
esp_err_t statusPage(httpd_req_t* request) {
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
  Serial.println("HTTP GET /");
  return httpd_resp_sendstr(request,
      "<!doctype html><html lang=en><meta charset=utf-8>"
      "<meta name=viewport content='width=device-width,initial-scale=1'>"
      "<title>Rover FPV</title><h1>Rover FPV</h1>"
      "<p>Camera check passed. Video stopped.</p></html>");
}

void stationEvent(void*, esp_event_base_t, int32_t id, void*) {
  if (id == WIFI_EVENT_AP_STACONNECTED) Serial.println("station=connected");
  if (id == WIFI_EVENT_AP_STADISCONNECTED) Serial.println("station=disconnected");
}

#define CHECK_STEP(call) do { \
  esp_err_t result = (call); \
  if (result != ESP_OK) return result; \
} while (0)

esp_err_t configureNetwork() {
  CHECK_STEP(esp_netif_init());
  CHECK_STEP(esp_event_loop_create_default());
  auto* ap = esp_netif_create_default_wifi_ap();
  if (!ap) return ESP_FAIL;

  // Keep the default DHCP server and verify its gateway before advertising.
  esp_netif_ip_info_t ip = {};
  CHECK_STEP(esp_netif_get_ip_info(ap, &ip));
  if (ip.ip.addr != ESP_IP4TOADDR(192, 168, 4, 1)) return ESP_ERR_INVALID_STATE;

  wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  CHECK_STEP(esp_wifi_init(&init));
  CHECK_STEP(esp_wifi_set_storage(WIFI_STORAGE_RAM));
  CHECK_STEP(esp_wifi_set_mode(WIFI_MODE_AP));
  CHECK_STEP(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, stationEvent, nullptr));

  // Configure security before starting the radio, including on a fresh board.
  wifi_config_t config = {};
  config.ap.ssid_len = sizeof(wifi_settings::ssid) - 1;
  memcpy(config.ap.ssid, wifi_settings::ssid, config.ap.ssid_len);
  memcpy(config.ap.password, wifi_settings::passphrase, sizeof(wifi_settings::passphrase));
  config.ap.authmode = WIFI_AUTH_WPA2_PSK;
  config.ap.pairwise_cipher = WIFI_CIPHER_TYPE_CCMP;
  config.ap.max_connection = 1;
  config.ap.channel = 6;
  CHECK_STEP(esp_wifi_set_config(WIFI_IF_AP, &config));
  CHECK_STEP(esp_wifi_start());

  httpd_handle_t server = nullptr;
  httpd_config_t options = HTTPD_DEFAULT_CONFIG();
  CHECK_STEP(httpd_start(&server, &options));
  httpd_uri_t root = {};
  root.uri = "/";
  root.method = HTTP_GET;
  root.handler = statusPage;
  esp_err_t result = httpd_register_uri_handler(server, &root);
  if (result != ESP_OK) httpd_stop(server);
  return result;
}
#undef CHECK_STEP
}  // namespace

void startCameraNetwork() {
  esp_err_t error = configureNetwork();
  if (error != ESP_OK) {
    esp_wifi_stop();
    Serial.printf("FAIL stage=network error=%s\n", esp_err_to_name(error));
    return;
  }
  Serial.printf("SoftAP ssid=%s auth=WPA2 max_stations=1\n", wifi_settings::ssid);
  Serial.println("viewer=http://192.168.4.1/");
}
