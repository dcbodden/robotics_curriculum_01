// One Wi-Fi association, one small HTTP server, no MJPEG or video traffic.
#include <Arduino.h>
#include <WiFi.h>
#include <atomic>
#include "wifi_settings.h"
#include "camera_setup.h"
#ifdef CLOCK_PROBE
#include <driver/ledc.h>
#elif defined(CAPTURE_PROBE)
// Internal esp32-camera hooks for this diagnostic only.
extern "C" void cam_stop(void);
extern "C" void cam_start(void);
#endif

namespace {
WiFiServer server(80);
bool started = false;
std::atomic<uint32_t> maxGap[2] = {};
#ifdef CLOCK_PROBE
bool clockOn = false;

bool configureClock() {
  ledc_timer_config_t timer = {};
  timer.speed_mode = LEDC_LOW_SPEED_MODE;
  timer.timer_num = LEDC_TIMER_0;
  timer.duty_resolution = LEDC_TIMER_1_BIT;
  timer.freq_hz = REFERENCE_XCLK_HZ;
  timer.clk_cfg = LEDC_AUTO_CLK;
  if (ledc_timer_config(&timer) != ESP_OK) return false;
  ledc_channel_config_t output = {};
  output.gpio_num = XCLK_GPIO_NUM;
  output.speed_mode = timer.speed_mode;
  output.channel = LEDC_CHANNEL_0;
  output.timer_sel = timer.timer_num;
  output.duty = 0;
  return ledc_channel_config(&output) == ESP_OK &&
         ledc_get_freq(timer.speed_mode, timer.timer_num) == REFERENCE_XCLK_HZ;
}

bool setClock(bool enable) {
  if (ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, enable ? 1 : 0) != ESP_OK ||
      ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0) != ESP_OK) return false;
  clockOn = enable;
  Serial.printf("xclk_hz=%u\n", enable ? REFERENCE_XCLK_HZ : 0u);
  return true;
}
#else
bool cameraOn = false;
#ifdef CAPTURE_PROBE
bool paused = false;
#endif
camera_fb_t* held[2] = {};

void releaseBuffers() {
  for (auto& frame : held) {
    if (frame) esp_camera_fb_return(frame);
    frame = nullptr;
  }
}

#endif

void measureGap(void*) {
  auto& gap = maxGap[xPortGetCoreID()];
  uint32_t last = millis();
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(10));
    uint32_t now = millis();
    if (now - last > gap.load()) gap.store(now - last);
    last = now;
  }
}

constexpr char page[] = R"HTML(<!doctype html>
<html lang="en"><meta charset="utf-8"><title>Rover timing test</title>
<h1>Rover timing test</h1>
<p>Keep this tab open. No video is sent.</p>
<pre id="results"></pre>
<script>
const results = document.getElementById('results');
async function get(path) {
  const response = await fetch(path, {cache:'no-store'});
  if (!response.ok) throw Error(await response.text());
  return response.text();
}
async function sample(label) {
  results.textContent += label + ' (ms): ';
  for (let i=0; i<10; i++) {
    const before = performance.now();
    await get('/probe');
    results.textContent += Math.round(performance.now()-before) + ' ';
    await new Promise(resolve => setTimeout(resolve, 300));
  }
  results.textContent += '\n';
}
async function run() {
)HTML"
#ifdef CLOCK_PROBE
R"HTML(
  document.querySelector('h1').textContent = 'Rover clock test';
  await sample('Clock off');
  for (let pass = 1; pass <= 2; pass++) {
    try {
      await get('/clock-on');
      await new Promise(resolve => setTimeout(resolve, 1500));
      await sample('Clock on ' + pass);
    } finally {
      await get('/clock-off');
    }
    await new Promise(resolve => setTimeout(resolve, 1500));
    await sample('Clock off ' + pass);
  }
)HTML"
#else
R"HTML(
  await sample('Camera off');
  results.textContent += 'Starting camera...\n';
  await get('/start');
  await new Promise(resolve => setTimeout(resolve, 1500));
  await sample('Camera on ');
  await get('/hold');
  try {
    await new Promise(resolve => setTimeout(resolve, 1500));
    await sample('Both held ');
)HTML"
#ifdef CAPTURE_PROBE
R"HTML(
    await get('/pause');
    await new Promise(resolve => setTimeout(resolve, 1500));
    await sample('Paused    ');
)HTML"
#endif
R"HTML(
  } finally {
    await get('/release');
  }
  await new Promise(resolve => setTimeout(resolve, 1500));
  await sample('Released  ');
)HTML"
#endif
R"HTML(
  results.textContent += 'Done. Reset the board to repeat.';
}
run().catch(e => results.textContent += 'Test stopped: ' + e.message);
</script></html>)HTML";

void reply(WiFiClient& client, const char* body, const char* status = "200 OK") {
  client.printf("HTTP/1.1 %s\r\nContent-Type: text/html\r\nCache-Control: no-store\r\n"
                "Content-Length: %u\r\nConnection: close\r\n\r\n", status, strlen(body));
  client.print(body);
}
}  // namespace

void setup() {
  Serial.begin(115200);
#ifdef CLOCK_PROBE
  Serial.println("firmware=reference-camera-clock version=1");
  if (!configureClock()) {
    Serial.println("FAIL stage=clock");
    return;
  }
#elif defined(CAPTURE_PROBE)
  Serial.println("firmware=reference-camera-capture version=1");
#else
  Serial.println("firmware=reference-camera-probe version=2");
#endif
  if (wifi_settings::error[0] || !psramFound()) {
    Serial.println("Check local credentials and PSRAM");
    return;
  }
  WiFi.persistent(false);
  if (!WiFi.softAP(wifi_settings::ssid, wifi_settings::passphrase, 1, false, 1)) {
    WiFi.mode(WIFI_OFF);
    Serial.println("FAIL stage=softap");
    return;
  }
  for (int core = 0; core < 2; ++core) {
    if (xTaskCreatePinnedToCore(measureGap, "gap", 2048, nullptr, 1, nullptr, core) != pdPASS) {
      Serial.println("FAIL stage=probe");
      return;
    }
  }
  server.begin();
  started = server;
  if (started) Serial.println("camera=off test=http://192.168.4.1/");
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
  client.setTimeout(3);
  const String request = client.readStringUntil('\n');
  const uint32_t start = millis();
  while (millis() - start < 3000 && client.connected()) {
    if (client.readStringUntil('\n') == "\r") break;
  }
  if (request.startsWith("GET /probe ")) {
#ifdef CLOCK_PROBE
    Serial.printf("clock=%d gap_ms=%u,%u\n", clockOn, maxGap[0].exchange(0), maxGap[1].exchange(0));
    reply(client, "ok");
  } else if (request.startsWith("GET /clock-on ") || request.startsWith("GET /clock-off ")) {
    if (setClock(request.startsWith("GET /clock-on "))) reply(client, "ok");
    else reply(client, "Clock update failed", "500 Clock error");
  } else if (request.startsWith("GET / ")) {
    reply(client, clockOn ? "Reset the board to repeat the clock test." : page);
#else
    Serial.printf("camera=%d gap_ms=%u,%u\n", cameraOn, maxGap[0].exchange(0), maxGap[1].exchange(0));
    reply(client, "ok");
  } else if (request.startsWith("GET /start ") && !cameraOn) {
    cameraOn = initializeReferenceCamera();
    Serial.printf("camera_init=%d\n", cameraOn);
    maxGap[0].store(0);
    maxGap[1].store(0);
    if (cameraOn) reply(client, "ok");
    else reply(client, "Camera initialization failed. Reset the board.", "500 Camera error");
  } else if (request.startsWith("GET /hold ") && cameraOn && !held[0]) {
    held[0] = esp_camera_fb_get();
    if (held[0]) held[1] = esp_camera_fb_get();
    if (held[0] && held[1]) {
      Serial.println("buffers=held");
      reply(client, "ok");
    } else {
      releaseBuffers();
      reply(client, "Could not acquire both frames", "500 Capture error");
    }
#ifdef CAPTURE_PROBE
  } else if (request.startsWith("GET /pause ") && held[0] && held[1] && !paused) {
    cam_stop();
    paused = true;
    Serial.println("capture=paused");
    reply(client, "ok");
#endif
  } else if (request.startsWith("GET /release ") && cameraOn) {
    releaseBuffers();
#ifdef CAPTURE_PROBE
    if (paused) {
      cam_start();
      paused = false;
      // Both buffers had been checked out, so a returned frame must be new.
      camera_fb_t* frame = esp_camera_fb_get();
      if (!frame) {
        reply(client, "Capture did not resume. Reset board.", "500 Capture error");
        client.stop();
        return;
      }
      Serial.printf("capture=resumed bytes=%u\n", frame->len);
      esp_camera_fb_return(frame);
    }
#endif
    Serial.println("buffers=released");
    reply(client, "ok");
  } else if (request.startsWith("GET / ")) {
    reply(client, cameraOn ? "Reset the board to repeat the timing test." : page);
#endif
  } else {
    reply(client, "Unknown request", "404 Not Found");
  }
  client.stop();
}
