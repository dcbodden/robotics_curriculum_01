#include "credentials.h"
#include "esp_random.h"
#include "esp_check.h"
#include "esp_http_server.h"
#if REFERENCE_STAGE == 4
#include "fixed.h"
#endif
#include "examples.inc"
#if REFERENCE_STAGE == 4
#undef esp_camera_fb_get
#undef esp_camera_fb_return
#endif

#if REFERENCE_STAGE == 3
static int board_camera_init(void)
{
    // Same GOOUUU v1.5 wiring and capture profile as the Arduino controls.
    const camera_config_t config = {
        .pin_pwdn = -1, .pin_reset = -1, .pin_xclk = 15,
        .pin_sccb_sda = 4, .pin_sccb_scl = 5,
        .pin_d0 = 11, .pin_d1 = 9, .pin_d2 = 8, .pin_d3 = 10,
        .pin_d4 = 12, .pin_d5 = 18, .pin_d6 = 17, .pin_d7 = 16,
        .pin_vsync = 6, .pin_href = 7, .pin_pclk = 13,
        .xclk_freq_hz = 20000000,
        .ledc_timer = LEDC_TIMER_0, .ledc_channel = LEDC_CHANNEL_0,
        .pixel_format = PIXFORMAT_JPEG, .frame_size = FRAMESIZE_VGA,
        .jpeg_quality = 12, .fb_count = 1,
        .fb_location = CAMERA_FB_IN_PSRAM, .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
    };
    return esp_camera_init(&config);
}
#endif
#if REFERENCE_STAGE >= 3
static const httpd_uri_t stream = {
    .uri = "/stream", .method = HTTP_GET, .handler = jpg_stream_httpd_handler,
};
#endif

static void start(const wifi_credentials_t *settings)
{
    wifi_init_softap(settings);
    ESP_LOGI(TAG, "reference=%d channel=11 boot=%08lx", REFERENCE_STAGE, (unsigned long)esp_random());
#if REFERENCE_STAGE == 3
    ESP_ERROR_CHECK(board_camera_init());
    sensor_t *sensor = esp_camera_sensor_get();
    ESP_ERROR_CHECK(sensor && sensor->id.PID == OV3660_PID ? ESP_OK : ESP_FAIL);
    ESP_LOGI(TAG, "OV3660 VGA JPEG ready");
#elif REFERENCE_STAGE == 4
    prepare_fixed();
#endif
#if REFERENCE_STAGE >= 2
    httpd_handle_t server = start_webserver();
    ESP_ERROR_CHECK(server ? ESP_OK : ESP_FAIL);
#if REFERENCE_STAGE >= 3
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &stream));
#endif
#endif
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    with_wifi_credentials(start);
}
