#include <Arduino.h>
#include <WiFi.h>
#include <esp_http_server.h>
#include <atomic>
#include <esp_camera.h>
#include "mjpeg.h"
#include "viewer.h"
#include <esp_wifi.h>
#include "network.h"
#include "wifi_settings.h"

namespace {
// Keep the public viewer and admission endpoint available while port 81
// is occupied sending JPEGs. Only the video server owns camera buffers.
std::atomic<bool> streaming{false};
std::atomic<bool> reportNextFrame{false};

esp_err_t showViewer(httpd_req_t* request) {
  Serial.println("HTTP GET /");
  httpd_resp_set_type(request, "text/html; charset=utf-8");
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
  return httpd_resp_sendstr(request, viewerHtml);
}

esp_err_t requestStream(httpd_req_t* request) {
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
  if (streaming.load()) {
    reportNextFrame.store(true);
    Serial.println("stream=busy status=409");
    httpd_resp_set_status(request, "409 Conflict");
    httpd_resp_set_type(request, "text/plain");
    return httpd_resp_sendstr(request, "Stream already in use");
  }
  httpd_resp_set_status(request, "307 Temporary Redirect");
  httpd_resp_set_hdr(request, "Location", "http://192.168.4.1:81/video");
  return httpd_resp_send(request, nullptr, 0);
}

esp_err_t sendVideo(httpd_req_t* request) {
  streaming.store(true);
  reportNextFrame.store(true);
  Serial.println("stream=started");
  httpd_resp_set_type(request, streamType);
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
  auto write = [request](const void* data, size_t length) {
    return httpd_resp_send_chunk(request, static_cast<const char*>(data), length) == ESP_OK;
  };
  while (true) {
    camera_fb_t* frame = esp_camera_fb_get();
    if (!frame) {
      Serial.println("stream=capture_failed");
      break;
    }
    const bool sent = frame->format == PIXFORMAT_JPEG &&
                      sendJpeg(frame->buf, frame->len, write);
    if (sent && reportNextFrame.exchange(false)) {
      Serial.printf("stream=sent frame=%ux%u bytes=%u\n", frame->width, frame->height, frame->len);
    }
    esp_camera_fb_return(frame);
    if (!sent) break;
  }
  streaming.store(false);
  Serial.println("stream=closed");
  return ESP_FAIL;  // Close the interrupted multipart connection.
}

esp_err_t route(httpd_handle_t server, const char* path, esp_err_t (*handler)(httpd_req_t*)) {
  httpd_uri_t uri = {};
  uri.uri = path;
  uri.method = HTTP_GET;
  uri.handler = handler;
  return httpd_register_uri_handler(server, &uri);
}

// Use the Arduino-ESP32 WiFiAccessPoint setup with RAM-only credentials.
// Verify the effective configuration before advertising the viewer URL.
esp_err_t configureNetwork() {
  WiFi.persistent(false);
  WiFi.onEvent([](WiFiEvent_t event) {
    if (event == ARDUINO_EVENT_WIFI_AP_STACONNECTED) Serial.println("station=connected");
    if (event == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) Serial.println("station=disconnected");
  });
  if (!WiFi.softAP(wifi_settings::ssid, wifi_settings::passphrase, 11, false, 1)) {
    return ESP_FAIL;
  }
  wifi_config_t config = {};
  if (WiFi.getMode() != WIFI_AP || WiFi.softAPIP() != IPAddress(192, 168, 4, 1) ||
      esp_wifi_get_config(WIFI_IF_AP, &config) != ESP_OK ||
      config.ap.authmode != WIFI_AUTH_WPA2_PSK ||
      config.ap.pairwise_cipher != WIFI_CIPHER_TYPE_CCMP ||
      config.ap.max_connection != 1) {
    return ESP_ERR_INVALID_STATE;
  }
  Serial.printf("channel=%u beacon_interval=%u\n", config.ap.channel, config.ap.beacon_interval);

  httpd_handle_t viewer = nullptr, video = nullptr;
  httpd_config_t options = HTTPD_DEFAULT_CONFIG();
  options.max_open_sockets = 3;
  options.lru_purge_enable = true;
  options.send_wait_timeout = 3;
  esp_err_t result = httpd_start(&viewer, &options);
  if (result != ESP_OK) return result;
  result = route(viewer, "/", showViewer);
  if (result == ESP_OK) result = route(viewer, "/stream", requestStream);
  options.stack_size = 8192;
  options.server_port = 81;
  ++options.ctrl_port;
  options.max_open_sockets = 1;
  if (result == ESP_OK) result = httpd_start(&video, &options);
  if (result == ESP_OK) result = route(video, "/video", sendVideo);
  if (result != ESP_OK) {
    if (video) httpd_stop(video);
    httpd_stop(viewer);
  }
  return result;
}
}  // namespace

void startCameraNetwork() {
  esp_err_t error = configureNetwork();
  if (error != ESP_OK) {
    WiFi.mode(WIFI_OFF);
    Serial.printf("FAIL stage=network error=%s\n", esp_err_to_name(error));
    return;
  }
  Serial.printf("SoftAP ssid=%s auth=WPA2 max_stations=1\n", wifi_settings::ssid);
  Serial.println("viewer=http://192.168.4.1/");
}
