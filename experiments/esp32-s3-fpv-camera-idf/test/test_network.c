// Host adapters model the SDK results without starting a radio or server.
#include "network.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const wifi_credentials_t settings = {"Synthetic-Network", "Synthetic-Only-Key"};
static ap_state_t actual;
static unsigned requested, starts, reads, serves, stops;
static int start_rc, read_rc, serve_rc;

int ap_start(unsigned channel, const wifi_credentials_t *cfg)
{
    assert(channel == requested && cfg == &settings);
    ++starts;
    return start_rc;
}

int ap_read(ap_state_t *state)
{
    assert(starts == 1);
    ++reads;
    *state = actual;
    return read_rc;
}

int ap_serve(unsigned boot, unsigned channel)
{
    assert(boot == 0x01abcdef && channel == requested);
    assert(reads == 1);
    ++serves;
    return serve_rc;
}

int ap_stop(void)
{
    ++stops;
    return 0;
}

static void check(bool success)
{
    starts = reads = serves = stops = 0;
    assert(start_camera_network(0x01abcdef, requested, &settings) == success);
    assert(starts == 1 && reads == !start_rc);
    assert(serves == (success || serve_rc != 0));
    assert(stops == !success);
}

static void workload(unsigned channel)
{
    requested = channel;
    actual = (ap_state_t){
        .ap_only = true, .channel = channel, .radio_channel = channel,
        .station_limit = 1, .wpa2 = true, .ccmp = true, .address_ok = true,
    };
    check(true);
    start_rc = -2; check(false); start_rc = 0;
    read_rc = -3; check(false); read_rc = 0;
    serve_rc = -4; check(false); serve_rc = 0;
    const ap_state_t reference = actual;
    actual.channel = channel == 1 ? 11 : 1; check(false); actual = reference;
    actual.radio_channel = 6; check(false); actual = reference;
    actual.station_limit = 2; check(false); actual = reference;
    actual.ap_only = false; check(false); actual = reference;
    actual.wpa2 = false; check(false); actual = reference;
    actual.ccmp = false; check(false); actual = reference;
    actual.address_ok = false; check(false);
}

int main(void)
{
    assert(channel_for_key('c') == 0 && channel_for_key('?') == 0);
    assert(channel_for_key('d') == 1 && channel_for_key('v') == 11);
    assert(channel_for_key('w') == 11);
    assert(!start_camera_network(1, 6, &settings));
    assert(!starts && !reads && !serves && !stops);
    workload(1);
    workload(11);
}
