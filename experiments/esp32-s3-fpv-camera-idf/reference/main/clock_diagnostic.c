// Opt-in TTL USB diagnostic. The generated examples supply SoftAP and /hello.
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>
#include "credentials.h"
#include "esp_app_desc.h"
#include "esp_check.h"
#include "esp_http_server.h"
#include "esp_random.h"
#include "examples.inc"

static void start_clock_network(const wifi_credentials_t *settings)
{
    wifi_init_softap(settings);
    ESP_ERROR_CHECK(start_webserver() ? ESP_OK : ESP_FAIL);
    printf("profile=clock channel=11 camera=off url=http://192.168.4.1/hello\n");
}

static bool wait_for_selection(void)
{
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    if (flags < 0 || fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK) < 0) {
        return false;
    }
    puts("select=k profile=clock radio=off");
    for (;;) {
        unsigned char key;
        if (read(STDIN_FILENO, &key, 1) == 1 && key == 'k') {
            return fcntl(STDIN_FILENO, F_SETFL, flags) == 0;
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void app_main(void)
{
    const esp_app_desc_t *app = esp_app_get_description();
    printf("boot=%08lx firmware=%s version=%s idf=%s driver=2.1.4 stage=5\n",
           (unsigned long)esp_random(), app->project_name, app->version, app->idf_ver);
    if (!wait_for_selection()) {
        puts("stage=selection status=failed radio=off");
        return;
    }
    ESP_ERROR_CHECK(nvs_flash_init());
    with_wifi_credentials(start_clock_network);
}
