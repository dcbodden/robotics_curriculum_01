// Host-only board adapter. Exercise the same checks and cleanup as app_main.
#include "bringup.h"
#include <assert.h>
#include <stdio.h>

enum fault {
    OK, FLASH_ERROR, WRONG_FLASH, NO_PSRAM, WRONG_PSRAM, INIT_ERROR,
    NO_SENSOR, WRONG_PID, NO_FRAME, NULL_DATA, INTERNAL, FORMAT, FRAME_SIZE,
    SHORT, BAD_START, BAD_END, DECODE_ERROR, DECODE_SIZE, DECODE_BYTES, STOP_ERROR
};
static enum fault fault;
static int starts, captures, returns, decodes, stops;
static uint8_t bytes[6];

int board_flash_size(uint32_t *size)
{
    *size = (fault == WRONG_FLASH ? 8u : 16u) << 20;
    return fault == FLASH_ERROR ? -1 : 0;
}

size_t board_psram_size(void)
{
    if (fault == NO_PSRAM) return 0;
    return (fault == WRONG_PSRAM ? 4u : 8u) << 20;
}

int board_camera_init(void)
{
    ++starts;
    return fault == INIT_ERROR ? -1 : 0;
}

unsigned board_sensor_pid(void)
{
    if (fault == NO_SENSOR) return 0;
    return fault == WRONG_PID ? 0x2640 : 0x3660;
}

probe_frame_t board_acquire(void)
{
    ++captures;
    if (fault == NO_FRAME) return (probe_frame_t){0};
    bytes[0] = bytes[4] = 0xff;
    bytes[1] = fault == BAD_START ? 0 : 0xd8;
    bytes[5] = fault == BAD_END ? 0 : 0xd9;
    return (probe_frame_t){
        .handle = bytes, .data = fault == NULL_DATA ? NULL : bytes,
        .length = fault == SHORT ? 1 : sizeof(bytes),
        .width = fault == FRAME_SIZE ? 320 : 640, .height = 480,
        .jpeg = fault != FORMAT, .external = fault != INTERNAL,
    };
}

int board_decode(const probe_frame_t *frame, decoded_image_t *image)
{
    assert(frame->handle == bytes && returns == 0);
    ++decodes;
    *image = (decoded_image_t){640, fault == DECODE_SIZE ? 240 : 480,
                              fault == DECODE_BYTES ? 0 : 614400};
    return fault == DECODE_ERROR ? -1 : 0;
}

void board_return(void *handle)
{
    assert(handle == bytes && !returns && !stops);
    ++returns;
}

int board_camera_stop(void)
{
    assert(returns == (captures && fault != NO_FRAME));
    ++stops;
    return fault == STOP_ERROR ? -1 : 0;
}

int main(void)
{
    for (fault = OK; fault <= STOP_ERROR; ++fault) {
        starts = captures = returns = decodes = stops = 0;
        bool passed = camera_bringup(fault, false);
        assert(passed == (fault == OK));
        assert(starts == (fault == OK || fault >= INIT_ERROR));
        assert(stops == (starts && fault != INIT_ERROR));
        assert(captures == (fault == OK || fault >= NO_FRAME));
        assert(returns == (captures && fault != NO_FRAME));
        assert(decodes == (fault == OK || fault >= DECODE_ERROR));
    }
    fault = OK;
    starts = captures = returns = decodes = stops = 0;
    assert(viewer_camera_ready(1));
    assert(viewer_camera_ready(1));
    assert(starts == 1 && returns == 1 && decodes == 1 && !stops);
    fault = BAD_END;
    starts = captures = returns = decodes = stops = 0;
    assert(!camera_bringup(2, true) && returns == 1 && stops == 1);
}
