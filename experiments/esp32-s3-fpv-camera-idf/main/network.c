#include "network.h"
#include <stdio.h>

unsigned channel_for_key(int key)
{
    if (key == 'd') return 1;
    if (key == 'v' || key == 'w') return 11;
    return 0;
}

bool start_camera_network(unsigned boot, unsigned channel, const wifi_credentials_t *settings)
{
    if (channel != 1 && channel != 11) {
        printf("boot=%08x FAIL stage=profile radio=off\n", boot);
        return false;
    }
    const char *stage = "ap_start";
    int rc = ap_start(channel, settings);
    ap_state_t state = {0};
    if (!rc) {
        stage = "ap_read";
        rc = ap_read(&state);
    }
    if (!rc) {
        printf("boot=%08x ap_only=%d channel=%u radio_channel=%u stations_max=%u "
               "wpa2_psk=%d ccmp=%d address_ok=%d\n",
               boot, state.ap_only, state.channel, state.radio_channel, state.station_limit,
               state.wpa2, state.ccmp, state.address_ok);
        stage = "ap_config";
        if (!state.ap_only || state.channel != channel || state.radio_channel != channel ||
            state.station_limit != 1 || !state.wpa2 || !state.ccmp || !state.address_ok) {
            rc = -1;
        }
    }
    if (!rc) {
        stage = "http";
        rc = ap_serve(boot, channel);
    }
    if (rc) {
        int stop_rc = ap_stop();
        printf("boot=%08x FAIL stage=%s rc=%d cleanup_rc=%d\n", boot, stage, rc, stop_rc);
        return false;
    }
    printf("boot=%08x PASS stage=network url=http://192.168.4.1/\n", boot);
    return true;
}
