#pragma once

typedef struct {
    char ssid[33];
    char passphrase[64];
} wifi_credentials_t;

// Only dispatch the network startup callback for validated local settings.
void with_wifi_credentials(void (*start)(const wifi_credentials_t *));
