#pragma once
#include <esp_freertos_hooks.h>

// The pinned SDK omits FreeRTOS runtime statistics. Sample the interrupted
// task at tick boundaries. This estimates occupancy and cannot time ISRs.
namespace link_trial {
enum Slot { IdleTask, Wifi, Tcpip, Camera, Other, Count };
static TaskHandle_t idle[2], wifi, tcpip;
static std::atomic<TaskHandle_t> camera{nullptr};
static std::atomic<unsigned> samples[2][Count]{};
static unsigned last[2][Count]{};
static std::atomic<unsigned> disconnects{0};

static void IRAM_ATTR tick() {
  const int core = xPortGetCoreID();
  const auto task = xTaskGetCurrentTaskHandle();
  const Slot slot = task == idle[core] ? IdleTask : task == wifi ? Wifi :
                    task == tcpip ? Tcpip : task == camera.load() ? Camera : Other;
  // One writer per core, no locking or logging in the interrupt.
  auto& value = samples[core][slot];
  value.store(value.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
}

static bool start(unsigned boot) {
  wifi = xTaskGetHandle("wifi");
  tcpip = xTaskGetHandle("tiT");
  for (int core = 0; core < 2; ++core) idle[core] = xTaskGetIdleTaskHandleForCPU(core);
  Serial.printf("boot=%08x sample_hz=%u wifi_found=%d tcpip_found=%d\n",
                boot, configTICK_RATE_HZ, !!wifi, !!tcpip);
  WiFi.onEvent([](WiFiEvent_t) { ++disconnects; }, ARDUINO_EVENT_WIFI_AP_STADISCONNECTED);
  return esp_register_freertos_tick_hook_for_cpu(tick, 0) == ESP_OK &&
         esp_register_freertos_tick_hook_for_cpu(tick, 1) == ESP_OK;
}

static void snapshot(unsigned boot, uint32_t now, const char* phase, bool emit) {
  unsigned delta[2][Count];
  for (int c = 0; c < 2; ++c) {
    for (int i = 0; i < Count; ++i) {
      const unsigned value = samples[c][i].load();
      delta[c][i] = value - last[c][i];
      last[c][i] = value;
    }
  }
  if (!emit) return;
  wifi_sta_list_t stations = {};
  const bool ok = esp_wifi_ap_get_sta_list(&stations) == ESP_OK;
  Serial.printf("boot=%08x ms=%u phase=%s stations=%d rssi=%d disconnects=%u "
                "ticks0=%u,%u,%u,%u,%u ticks1=%u,%u,%u,%u,%u\n",
                boot, now, phase, ok ? stations.num : -1,
                ok && stations.num == 1 ? stations.sta[0].rssi : 0, disconnects.load(),
                delta[0][0], delta[0][1], delta[0][2], delta[0][3], delta[0][4],
                delta[1][0], delta[1][1], delta[1][2], delta[1][3], delta[1][4]);
}
}  // namespace link_trial
