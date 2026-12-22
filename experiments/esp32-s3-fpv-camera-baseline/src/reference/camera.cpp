// Adapt the bundled Arduino-ESP32 CameraWebServer sketch for GOOUUU SoftAP.
// Compile the framework's own UI and HTTP handlers without face recognition.
#include <Arduino.h>
#include <WiFi.h>
#include <esp_camera.h>
#include "wifi_settings.h"
#include "camera_setup.h"
#undef BOARD_HAS_PSRAM
#include <app_httpd.cpp>

void setup() {
  Serial.begin(115200);
  Serial.println("firmware=reference-camera");
  if (wifi_settings::error[0] || !psramFound()) {
    Serial.println("Check local credentials and PSRAM");
    return;
  }
  if (!initializeReferenceCamera()) return;

  WiFi.persistent(false);
  if (!WiFi.softAP(wifi_settings::ssid, wifi_settings::passphrase, 1, false, 1)) {
    WiFi.mode(WIFI_OFF);
    Serial.println("SoftAP failed");
    return;
  }
  startCameraServer();
  Serial.print("CameraWebServer AP: ");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  delay(1000);
}
