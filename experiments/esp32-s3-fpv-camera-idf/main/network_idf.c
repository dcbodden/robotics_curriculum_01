#include "network.h"
#include "diagnostic_idf.h"
#include "viewer_idf.h"
#include <string.h>
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "nvs_flash.h"

// A boot has one owner for the default event loop and AP interface.
static esp_netif_t *netif;
static httpd_handle_t server;
static EventGroupHandle_t events;
static bool loop_created, wifi_initialized, handler_registered, started;

static void ap_event(void *arg, esp_event_base_t base, int32_t event, void *data)
{
    xEventGroupSetBits(events, BIT0);
}

#define TRY(call) do { esp_err_t err_ = (call); if (err_ != ESP_OK) return err_; } while (0)

int ap_start(unsigned channel, const wifi_credentials_t *settings)
{
    // Preserve the Arduino control's stored data even on an NVS error.
    TRY(nvs_flash_init());
    TRY(esp_netif_init());
    TRY(esp_event_loop_create_default());
    loop_created = true;
    esp_netif_config_t cfg = ESP_NETIF_DEFAULT_WIFI_AP();
    netif = esp_netif_new(&cfg);
    if (!netif) return ESP_ERR_NO_MEM;
    TRY(esp_netif_attach_wifi_ap(netif));
    TRY(esp_wifi_set_default_wifi_ap_handlers());

    events = xEventGroupCreate();
    if (!events) return ESP_ERR_NO_MEM;
    TRY(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_AP_START, ap_event, NULL));
    handler_registered = true;
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    TRY(esp_wifi_init(&init));
    wifi_initialized = true;
    TRY(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    TRY(esp_wifi_set_mode(WIFI_MODE_AP));

    wifi_config_t config = {0};
    config.ap.ssid_len = strlen(settings->ssid);
    memcpy(config.ap.ssid, settings->ssid, config.ap.ssid_len);
    memcpy(config.ap.password, settings->passphrase, strlen(settings->passphrase) + 1);
    config.ap.channel = channel;
    config.ap.max_connection = 1;
    config.ap.authmode = WIFI_AUTH_WPA2_PSK;
    config.ap.pairwise_cipher = WIFI_CIPHER_TYPE_CCMP;
    TRY(esp_wifi_set_config(WIFI_IF_AP, &config));
    TRY(esp_wifi_start());
    started = true;
    if (!(xEventGroupWaitBits(events, BIT0, pdTRUE, pdFALSE, pdMS_TO_TICKS(5000)) & BIT0))
        return ESP_ERR_TIMEOUT;
    return ESP_OK;
}

int ap_read(ap_state_t *state)
{
    wifi_mode_t mode;
    wifi_config_t actual;
    uint8_t primary;
    wifi_second_chan_t secondary;
    esp_netif_ip_info_t ip;
    TRY(esp_wifi_get_mode(&mode));
    TRY(esp_wifi_get_config(WIFI_IF_AP, &actual));
    TRY(esp_wifi_get_channel(&primary, &secondary));
    TRY(esp_netif_get_ip_info(netif, &ip));
    *state = (ap_state_t){
        .channel = actual.ap.channel, .radio_channel = primary,
        .station_limit = actual.ap.max_connection,
        .ap_only = mode == WIFI_MODE_AP,
        .wpa2 = actual.ap.authmode == WIFI_AUTH_WPA2_PSK,
        .ccmp = actual.ap.pairwise_cipher == WIFI_CIPHER_TYPE_CCMP,
        .address_ok = esp_ip4_addr1(&ip.ip) == 192 && esp_ip4_addr2(&ip.ip) == 168 &&
                      esp_ip4_addr3(&ip.ip) == 4 && esp_ip4_addr4(&ip.ip) == 1,
    };
    return ESP_OK;
}

int ap_serve(unsigned boot, unsigned channel)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.lru_purge_enable = true;
    config.send_wait_timeout = 3;
    TRY(httpd_start(&server, &config));
    return channel == 1 ? diagnostic_routes(server, boot) : viewer_routes(server, boot);
}

int ap_stop(void)
{
    // One-shot shutdown. Always try to stop the radio even if HTTP cleanup fails.
    int rc = server ? httpd_stop(server) : ESP_OK;
    if (started) TRY(esp_wifi_stop());
    if (handler_registered)
        TRY(esp_event_handler_unregister(WIFI_EVENT, WIFI_EVENT_AP_START, ap_event));
    if (netif) esp_netif_destroy_default_wifi(netif);
    if (wifi_initialized) TRY(esp_wifi_deinit());
    if (loop_created) TRY(esp_event_loop_delete_default());
    if (events) vEventGroupDelete(events);
    return rc;
}
