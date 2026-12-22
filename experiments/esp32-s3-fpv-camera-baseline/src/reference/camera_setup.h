#pragma once
#include <Arduino.h>
#include <esp_camera.h>
#define CAMERA_MODEL_ESP32S3_EYE
#include <camera_pins.h>

#ifndef REFERENCE_XCLK_HZ
#define REFERENCE_XCLK_HZ 20000000
#endif

inline bool initializeReferenceCamera() {
  camera_config_t c = {};
  c.pin_d0 = Y2_GPIO_NUM;
  c.pin_d1 = Y3_GPIO_NUM;
  c.pin_d2 = Y4_GPIO_NUM;
  c.pin_d3 = Y5_GPIO_NUM;
  c.pin_d4 = Y6_GPIO_NUM;
  c.pin_d5 = Y7_GPIO_NUM;
  c.pin_d6 = Y8_GPIO_NUM;
  c.pin_d7 = Y9_GPIO_NUM;
  c.pin_sccb_sda = SIOD_GPIO_NUM;
  c.pin_sccb_scl = SIOC_GPIO_NUM;
  c.pin_pwdn = PWDN_GPIO_NUM;
  c.pin_reset = RESET_GPIO_NUM;
  c.pin_xclk = XCLK_GPIO_NUM;
  c.pin_vsync = VSYNC_GPIO_NUM;
  c.pin_href = HREF_GPIO_NUM;
  c.pin_pclk = PCLK_GPIO_NUM;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.xclk_freq_hz = REFERENCE_XCLK_HZ;
  Serial.printf("xclk_hz=%d\n", c.xclk_freq_hz);
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_UXGA;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.fb_count = 2;
  c.jpeg_quality = 10;
  c.grab_mode = CAMERA_GRAB_LATEST;
  if (esp_camera_init(&c) != ESP_OK) {
    Serial.println("Camera initialization failed");
    return false;
  }
  sensor_t* sensor = esp_camera_sensor_get();
  if (!sensor || sensor->id.PID != OV3660_PID ||
      sensor->set_framesize(sensor, FRAMESIZE_VGA) != 0) {
    Serial.println("Check OV3660 and VGA configuration");
    return false;
  }
  sensor->set_vflip(sensor, 1);
  sensor->set_brightness(sensor, 1);
  sensor->set_saturation(sensor, -2);
  return true;
}
