#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "credentials.h"

typedef struct {
    unsigned channel;
    unsigned radio_channel;
    unsigned station_limit;
    bool ap_only;
    bool wpa2;
    bool ccmp;
    bool address_ok;
} ap_state_t;

unsigned channel_for_key(int key);
bool start_camera_network(unsigned boot, unsigned channel, const wifi_credentials_t *settings);

// Platform operations for a single AP startup per boot.
int ap_start(unsigned channel, const wifi_credentials_t *settings);
int ap_read(ap_state_t *state);
int ap_serve(unsigned boot, unsigned channel);
int ap_stop(void);
