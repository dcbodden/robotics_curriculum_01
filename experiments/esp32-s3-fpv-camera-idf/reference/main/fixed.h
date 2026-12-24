// Stage 4 supplies one immutable PSRAM frame to the synchronous example.
#include "esp_camera.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

extern const uint8_t jpeg_start[] asm("_binary_fixed_jpg_start");
extern const uint8_t jpeg_end[] asm("_binary_fixed_jpg_end");
static camera_fb_t fixed_frame = {
    .width = 640, .height = 480, .format = PIXFORMAT_JPEG,
};

static void prepare_fixed(void)
{
    fixed_frame.len = jpeg_end - jpeg_start;
    fixed_frame.buf = heap_caps_malloc(fixed_frame.len, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_ERROR_CHECK(fixed_frame.buf ? ESP_OK : ESP_ERR_NO_MEM);
    memcpy(fixed_frame.buf, jpeg_start, fixed_frame.len);
    ESP_LOGI("fixed", "camera=off bytes=%u target_fps=10", (unsigned)fixed_frame.len);
}

static camera_fb_t *next_fixed(void)
{
    static TickType_t last;
    TickType_t elapsed = xTaskGetTickCount() - last;
    const TickType_t period = pdMS_TO_TICKS(100);
    if (elapsed < period) {
        vTaskDelay(period - elapsed);
    }
    last = xTaskGetTickCount();
    return &fixed_frame;
}

// Only substitute the frame provider. Keep all upstream send and log calls.
#define esp_camera_fb_get() next_fixed()
#define esp_camera_fb_return(frame) ((void)(frame))
