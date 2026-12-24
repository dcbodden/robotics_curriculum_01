#pragma once

#include "bringup.h"

typedef struct {
    int fd;
    int64_t last_us;
    unsigned fresh, stale, sent, errors, max_write_us;
    uint64_t bytes;
} stream_t;

typedef enum { FRAME_SENT, CAPTURE_ERROR, INVALID_FRAME, SEND_ERROR, STOP_REQUESTED } frame_result_t;

// A stopping stream retains its reservation until its worker finishes cleanup.
bool stream_claim(unsigned token);
bool stream_stop(unsigned token);
void stream_disconnect(void);
bool stream_running(void);
void stream_release(void);

bool stream_header(stream_t *stream);
frame_result_t stream_frame(stream_t *stream);

// Platform adapters. A positive return indicates progress, zero asks for a
// retry after yielding, and a negative value terminates the connection.
int stream_write(int fd, const void *data, size_t size);
int64_t stream_now(void);
