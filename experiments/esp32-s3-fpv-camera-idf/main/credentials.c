#include <stdio.h>
#include "credentials.h"
#include "wifi_settings.h"

void with_wifi_credentials(void (*start)(const wifi_credentials_t *))
{
    if (!credentials.ssid[0] || !credentials.passphrase[0]) {
        puts("stage=credentials status=invalid radio=off");
        return;
    }
    start(&credentials);
}
