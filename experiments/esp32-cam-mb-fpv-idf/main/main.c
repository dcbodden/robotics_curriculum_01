#include <stdio.h>
#include "esp_app_desc.h"
#include "esp_random.h"
#include "esp_system.h"
#include "credentials.h"
#include "network.h"

static unsigned boot;

static void start_network(const wifi_credentials_t *settings)
{
    start_camera_network(boot, 11, settings);
}

void app_main(void)
{
    const esp_app_desc_t *app = esp_app_get_description();
    boot = esp_random();
    printf("firmware=%s version=%s idf=%s boot=%08x reset_reason=%d\n",
           app->project_name, app->version, app->idf_ver, boot, (int)esp_reset_reason());
    printf("boot=%08x mode=wifi_first requested_channel=11 camera=off\n", boot);
    printf("boot=%08x profile=qvga xclk_hz=%d gate_xclk=%d\n",
           boot, FPV_XCLK_HZ, FPV_XCLK_GATE);
    with_wifi_credentials(start_network);
}
