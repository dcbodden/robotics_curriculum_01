#include <Arduino.h>
#include <esp_camera.h>
#include <esp_jpg_decode.h>
#include <soc/esp32s3/spiram.h>
#include "bringup.h"
#include "wifi_settings.h"
#include "network.h"

namespace {
camera_config_t cameraConfig() {
  camera_config_t config = {};
  config.pin_pwdn = -1;
  config.pin_reset = -1;
  config.pin_xclk = 15;
  config.pin_sccb_sda = 4;
  config.pin_sccb_scl = 5;
  config.pin_d0 = 11;
  config.pin_d1 = 9;
  config.pin_d2 = 8;
  config.pin_d3 = 10;
  config.pin_d4 = 12;
  config.pin_d5 = 18;
  config.pin_d6 = 17;
  config.pin_d7 = 16;
  config.pin_vsync = 6;
  config.pin_href = 7;
  config.pin_pclk = 13;
  config.xclk_freq_hz = 20000000;
  config.ledc_timer = LEDC_TIMER_0;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_VGA;
  config.jpeg_quality = 12;
  config.fb_count = 1;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  return config;
}

// Count decoded pixels in blocks without allocating a second image.
struct DecodeCheck {
  const camera_fb_t& frame;
  size_t pixels;
};

size_t readJpeg(void* arg, size_t offset, uint8_t* out, size_t length) {
  const auto& frame = static_cast<DecodeCheck*>(arg)->frame;
  if (offset >= frame.len) return 0;
  if (length > frame.len - offset) length = frame.len - offset;
  if (out) memcpy(out, frame.buf + offset, length);
  return length;
}

bool countPixels(void* arg, uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                 uint8_t* data) {
  if (!data) return true;  // Decoder start and finish notifications.
  auto& check = *static_cast<DecodeCheck*>(arg);
  if (x + w > check.frame.width || y + h > check.frame.height) return false;
  check.pixels += size_t(w) * h;
  return true;
}

struct CameraBoard {
  uint32_t flashBytes() { return ESP.getFlashChipSize(); }
  uint32_t psramBytes() { return psramFound() ? esp_spiram_get_size() : 0; }

  int beginCamera() {
    const auto config = cameraConfig();
    return esp_camera_init(&config);
  }

  unsigned sensorId() {
    const auto* sensor = esp_camera_sensor_get();
    return sensor ? sensor->id.PID : 0;
  }

  camera_fb_t* capture() { return esp_camera_fb_get(); }
  void release(camera_fb_t* frame) { esp_camera_fb_return(frame); }

  bool decodeVga(const camera_fb_t& frame) {
    if (frame.format != PIXFORMAT_JPEG) return false;
    DecodeCheck check{frame, 0};
    return esp_jpg_decode(frame.len, JPG_SCALE_NONE, readJpeg, countPixels,
                          &check) == ESP_OK &&
           check.pixels == frame.width * frame.height;
  }
};
}  // namespace

void setup() {
  Serial.begin(115200);
  CameraBoard board;
  if (!checkCamera(board, Serial)) return;
  if (wifi_settings::error[0]) {
    Serial.printf("FAIL stage=credentials reason=%s\n", wifi_settings::error);
    return;
  }
  startCameraNetwork();
}

void loop() {
  delay(1000);
}
