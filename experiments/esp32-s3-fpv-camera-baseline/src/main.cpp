#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32-S3 FPV baseline | build check only | camera inactive");
}

void loop() {
  delay(1000);
}
