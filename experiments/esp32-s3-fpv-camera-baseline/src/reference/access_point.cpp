// Based on Arduino-ESP32 2.0.17 WiFiAccessPoint, with no LED controls.
#include <Arduino.h>
#include <WiFi.h>
#include "wifi_settings.h"

namespace {
WiFiServer server(80);
bool started = false;
}

void setup() {
  Serial.begin(115200);
  Serial.println("firmware=reference-ap camera=off");
  if (wifi_settings::error[0]) {
    Serial.printf("FAIL stage=credentials reason=%s\n", wifi_settings::error);
    return;
  }
  WiFi.persistent(false);
  if (!WiFi.softAP(wifi_settings::ssid, wifi_settings::passphrase, 1, false, 1)) {
    WiFi.mode(WIFI_OFF);
    Serial.println("FAIL stage=softap");
    return;
  }
  server.begin();
  started = server;
  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());
  Serial.println(started ? "Server started" : "FAIL stage=server");
}

void loop() {
  if (!started) {
    delay(100);
    return;
  }
  WiFiClient client = server.available();
  if (!client) {
    delay(1);
    return;
  }
  Serial.println("reference client connected");
  const uint32_t start = millis();
  bool blank = true;
  while (client.connected() && millis() - start < 3000) {
    if (!client.available()) {
      delay(1);
      continue;
    }
    int c = client.read();
    if (c == '\n' && blank) {
      client.print("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\n"
                   "Cache-Control: no-store\r\nConnection: close\r\n\r\n"
                   "Rover reference AP - camera off\n");
      Serial.println("reference page sent");
      break;
    }
    if (c != '\r') blank = c == '\n';
  }
  client.stop();
}
