#pragma once
#include <driver/pcnt.h>
#include <esp_jpg_decode.h>
#include <esp32s3/rom/gpio.h>
#include <soc/gpio_sig_map.h>
#include "sensor_trial.h"

namespace sensor_trial {
// Tap the already configured VSYNC input without changing its pulls,
// camera routing or interrupt handler. No pulse interrupts are needed.
inline bool startCounter(int pin) {
  pcnt_config_t cfg = {};
  cfg.pulse_gpio_num = cfg.ctrl_gpio_num = PCNT_PIN_NOT_USED;
  cfg.unit = PCNT_UNIT_0;
  cfg.channel = PCNT_CHANNEL_0;
  cfg.pos_mode = PCNT_COUNT_INC;
  cfg.neg_mode = PCNT_COUNT_DIS;
  cfg.lctrl_mode = cfg.hctrl_mode = PCNT_MODE_KEEP;
  cfg.counter_h_lim = 32767;
  cfg.counter_l_lim = -1;
  if (pcnt_unit_config(&cfg) != ESP_OK) return false;
  gpio_matrix_in(pin, PCNT_SIG_CH0_IN0_IDX, false);
  return pcnt_counter_clear(cfg.unit) == ESP_OK && pcnt_counter_resume(cfg.unit) == ESP_OK;
}

inline int pulses() {
  int16_t value;
  return pcnt_get_counter_value(PCNT_UNIT_0, &value) == ESP_OK ? value : -1;
}

// Verify the first two fresh frames of each window without allocating
// another image. Steady-state capture only checks format and markers.
inline bool decode(const camera_fb_t& frame) {
  struct Check {
    const camera_fb_t& frame;
    size_t pixels;
  } check{frame, 0};
  auto read = [](void* ctx, size_t offset, uint8_t* out, size_t length) -> size_t {
    const auto& f = static_cast<Check*>(ctx)->frame;
    if (offset >= f.len) return 0;
    if (length > f.len - offset) length = f.len - offset;
    if (out) memcpy(out, f.buf + offset, length);
    return length;
  };
  auto write = [](void* ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t* data) {
    if (!data) return true;
    if (x + w > 640 || y + h > 480) return false;
    static_cast<Check*>(ctx)->pixels += size_t(w) * h;
    return true;
  };
  return esp_jpg_decode(frame.len, JPG_SCALE_NONE, read, write, &check) == ESP_OK &&
         check.pixels == 640 * 480;
}

struct Device {
  sensor_t* sensor;
  unsigned boot;
  bool available() const {
    return sensor && sensor->id.PID == OV3660_PID && sensor->get_reg && sensor->set_reg;
  }
  int read() {
    int value = sensor->get_reg(sensor, control, 0xff);
    Serial.printf("boot=%08x ms=%u reg3008=%d\n", boot, millis(), value);
    return value;
  }
  bool write(int value) {
    int rc = sensor->set_reg(sensor, control, standby, value);
    Serial.printf("boot=%08x ms=%u standby_bit=%d write_rc=%d\n", boot, millis(), !!value, rc);
    return rc == 0;
  }
  uint32_t now() { return millis(); }
  void wait(uint32_t ms) { delay(ms); }
};
}  // namespace sensor_trial
