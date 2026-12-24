#include "bringup.h"
#include <stdio.h>

static const char *check_frame(unsigned boot, const probe_frame_t *frame)
{
    const uint8_t *data = frame->data;
    const size_t n = frame->length;
    printf("boot=%08x frame=%zux%zu bytes=%zu jpeg=%d external=%d\n",
           boot, frame->width, frame->height, n, frame->jpeg, frame->external);
    if (!data || !frame->external || !frame->jpeg ||
        frame->width != VGA_WIDTH || frame->height != VGA_HEIGHT) {
        return "frame";
    }
    if (n < 5 || data[0] != 0xff || data[1] != 0xd8 ||
        data[n - 2] != 0xff || data[n - 1] != 0xd9) {
        return "jpeg";
    }

    decoded_image_t image = {0};
    int rc = board_decode(frame, &image);
    printf("boot=%08x decode_rc=%d decoded=%zux%zu rgb565_bytes=%zu\n",
           boot, rc, image.width, image.height, image.bytes);
    if (rc != 0) return "decode";
    if (image.width != VGA_WIDTH || image.height != VGA_HEIGHT ||
        image.bytes != RGB565_BYTES) return "decoded_size";
    return NULL;
}

static const char *probe(unsigned boot, bool keep_running)
{
    uint32_t flash = 0;
    int rc = board_flash_size(&flash);
    size_t psram = board_psram_size();
    printf("boot=%08x flash_rc=%d flash_bytes=%u psram_bytes=%zu\n",
           boot, rc, (unsigned)flash, psram);
    if (rc != 0 || flash != 16 * 1024 * 1024) return "flash";
    if (psram != 8 * 1024 * 1024) return "psram";

    rc = board_camera_init();
    printf("boot=%08x camera_init_rc=%d\n", boot, rc);
    if (rc != 0) return "camera_init";
    unsigned pid = board_sensor_pid();
    printf("boot=%08x sensor_pid=0x%04x\n", boot, pid);
    const char *failure = "sensor";
    if (pid == 0x3660) {
        probe_frame_t frame = board_acquire();
        failure = "capture";
        if (frame.handle) {
            failure = check_frame(boot, &frame);
            board_return(frame.handle);
        }
    }
    if (!failure && keep_running) return NULL;
    rc = board_camera_stop();
    printf("boot=%08x camera_stop_rc=%d\n", boot, rc);
    if (!failure && rc != 0) return "camera_stop";
    return failure;
}

bool camera_bringup(unsigned boot, bool keep_running)
{
    const char *failure = probe(boot, keep_running);
    if (failure) {
        printf("boot=%08x FAIL stage=%s\n", boot, failure);
        return false;
    }
    printf("boot=%08x PASS camera=OV3660 jpeg=640x480\n", boot);
    return true;
}

// Called before HTTP startup or by the sole admitted stream worker.
// A failed startup needs a new boot, matching the camera-first check.
bool viewer_camera_ready(unsigned boot)
{
    static bool attempted, ready;
    if (!attempted) {
        attempted = true;
        ready = camera_bringup(boot, true);
    }
    return ready;
}
