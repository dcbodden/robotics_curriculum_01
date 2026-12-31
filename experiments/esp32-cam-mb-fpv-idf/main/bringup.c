#include "bringup.h"
#include <stdio.h>
#include <string.h>
#include "driver/ledc.h"
#include "esp_camera.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_memory_utils.h"
#include "esp_psram.h"

static bool xclk_running;

static esp_err_t xclk_resume(void)
{
    if (xclk_running) return ESP_OK;
    // Recreate the same LEDC channel that esp32-camera configured at init.
    const ledc_channel_config_t channel = {
        .gpio_num = 0, .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0, .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_0, .duty = 1, .hpoint = 0,
    };
    esp_err_t rc = ledc_channel_config(&channel);
    if (rc == ESP_OK) xclk_running = true;
    return rc;
}

static esp_err_t xclk_pause(void)
{
    if (!FPV_XCLK_GATE) return ESP_OK;
    if (!xclk_running) return ESP_OK;
    esp_err_t rc = ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
    if (rc == ESP_OK) xclk_running = false;
    return rc;
}

probe_frame_t board_acquire(void)
{
    bool resumed = !xclk_running;
    esp_err_t clock_rc = xclk_resume();
    if (clock_rc != ESP_OK) {
        printf("camera_xclk_resume_rc=%d\n", clock_rc);
        return (probe_frame_t){0};
    }
    if (resumed) {
        // The OV2640's first frame after a stopped XCLK may still carry the
        // prior exposure. Give its automatic controls one frame to settle.
        camera_fb_t *warmup = esp_camera_fb_get();
        if (!warmup) {
            xclk_pause();
            return (probe_frame_t){0};
        }
        esp_camera_fb_return(warmup);
    }
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        xclk_pause();
        return (probe_frame_t){0};
    }
    // Preserve the JPEG after returning the driver's framebuffer. The gated
    // profile pauses XCLK before Wi-Fi sends; the continuous profile does not.
    uint8_t *saved = heap_caps_malloc(fb->len, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (saved) memcpy(saved, fb->buf, fb->len);
    probe_frame_t frame = {
        .handle = saved, .data = saved, .length = fb->len,
        .width = fb->width, .height = fb->height,
        .timestamp_us = (int64_t)fb->timestamp.tv_sec * 1000000 + fb->timestamp.tv_usec,
        .jpeg = fb->format == PIXFORMAT_JPEG,
        .external = saved && esp_ptr_external_ram(saved),
    };
    esp_camera_fb_return(fb);
    clock_rc = xclk_pause();
    if (clock_rc != ESP_OK) {
        printf("camera_xclk_pause_rc=%d\n", clock_rc);
        heap_caps_free(saved);
        return (probe_frame_t){0};
    }
    return frame;
}

void board_return(void *handle)
{
    heap_caps_free(handle);
}

bool viewer_camera_ready(unsigned boot)
{
    static bool attempted, ready;
    if (attempted) return ready;
    attempted = true;

    uint32_t flash = 0;
    esp_err_t flash_rc = esp_flash_get_physical_size(esp_flash_default_chip, &flash);
    size_t psram = esp_psram_is_initialized() ? esp_psram_get_size() : 0;
    printf("boot=%08x flash_rc=%d flash_bytes=%u psram_bytes=%zu\n",
           boot, flash_rc, (unsigned)flash, psram);
    if (flash_rc != ESP_OK || flash != 4 * 1024 * 1024 || psram < 2 * 1024 * 1024) {
        printf("boot=%08x FAIL stage=memory\n", boot);
        return false;
    }

    // AI-Thinker-style 16-pin ESP32-CAM wiring, OV2640 JPEG in PSRAM.
    const camera_config_t config = {
        .pin_pwdn = 32, .pin_reset = -1, .pin_xclk = 0,
        .pin_sccb_sda = 26, .pin_sccb_scl = 27,
        .pin_d0 = 5, .pin_d1 = 18, .pin_d2 = 19, .pin_d3 = 21,
        .pin_d4 = 36, .pin_d5 = 39, .pin_d6 = 34, .pin_d7 = 35,
        .pin_vsync = 25, .pin_href = 23, .pin_pclk = 22,
        .xclk_freq_hz = FPV_XCLK_HZ,
        .ledc_timer = LEDC_TIMER_0, .ledc_channel = LEDC_CHANNEL_0,
        .pixel_format = PIXFORMAT_JPEG, .frame_size = FRAMESIZE_QVGA,
        .jpeg_quality = 12, .fb_count = 1,
        .fb_location = CAMERA_FB_IN_PSRAM, .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
    };
    esp_err_t rc = esp_camera_init(&config);
    printf("boot=%08x camera_init_rc=%d\n", boot, rc);
    if (rc != ESP_OK) return false;
    xclk_running = true;

    const sensor_t *sensor = esp_camera_sensor_get();
    printf("boot=%08x sensor_pid=0x%04x\n", boot, sensor ? sensor->id.PID : 0);
    probe_frame_t frame = {0};
    if (sensor && sensor->id.PID == OV2640_PID) frame = board_acquire();
    ready = frame.handle && frame.external && frame.jpeg && frame.width == FRAME_WIDTH &&
            frame.height == FRAME_HEIGHT && frame.length >= 5 &&
            frame.data[0] == 0xff && frame.data[1] == 0xd8 &&
            frame.data[frame.length - 2] == 0xff && frame.data[frame.length - 1] == 0xd9;
    printf("boot=%08x frame=%zux%zu bytes=%zu external=%d jpeg=%d\n",
           boot, frame.width, frame.height, frame.length, frame.external, frame.jpeg);
    if (frame.handle) board_return(frame.handle);
    if (!ready) {
        printf("boot=%08x FAIL stage=camera_probe deinit_rc=%d\n", boot, esp_camera_deinit());
        return false;
    }
    printf("boot=%08x PASS camera=OV2640 jpeg=320x240\n", boot);
    return true;
}
