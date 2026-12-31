#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { FRAME_WIDTH = 320, FRAME_HEIGHT = 240 };

typedef struct {
    void *handle;
    uint8_t *data;
    size_t length, width, height;
    int64_t timestamp_us;
    bool jpeg, external;
} probe_frame_t;

probe_frame_t board_acquire(void);
void board_return(void *handle);
bool viewer_camera_ready(unsigned boot);
