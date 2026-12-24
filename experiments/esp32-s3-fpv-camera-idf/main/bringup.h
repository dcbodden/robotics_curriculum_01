#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { VGA_WIDTH = 640, VGA_HEIGHT = 480, RGB565_BYTES = VGA_WIDTH * VGA_HEIGHT * 2 };

typedef struct {
    void *handle;
    uint8_t *data;
    size_t length, width, height;
    int64_t timestamp_us;
    bool jpeg, external;
} probe_frame_t;

typedef struct {
    size_t width, height, bytes;
} decoded_image_t;

// The host test supplies the same board operations with simulated failures.
int board_flash_size(uint32_t *bytes);
size_t board_psram_size(void);
int board_camera_init(void);
unsigned board_sensor_pid(void);
probe_frame_t board_acquire(void);
int board_decode(const probe_frame_t *frame, decoded_image_t *image);
void board_return(void *handle);
int board_camera_stop(void);

bool viewer_camera_ready(unsigned boot);
bool camera_bringup(unsigned boot, bool keep_running);
