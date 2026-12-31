#include "stream.h"
#include <limits.h>
#include <stdatomic.h>
#include <stdio.h>

static atomic_uint owner;
enum { SEND_TIMEOUT_US = 3000000 };

bool stream_claim(unsigned token)
{
    unsigned free_slot = 0;
    return token && token != UINT_MAX &&
           atomic_compare_exchange_strong(&owner, &free_slot, token);
}

bool stream_stop(unsigned token)
{
    return token && token != UINT_MAX &&
           atomic_compare_exchange_strong(&owner, &token, UINT_MAX);
}

void stream_disconnect(void)
{
    stream_stop(atomic_load(&owner));
}

bool stream_running(void)
{
    unsigned token = atomic_load(&owner);
    return token && token != UINT_MAX;
}

void stream_release(void)
{
    atomic_store(&owner, 0);
}

static bool write_all(int fd, const void *data, size_t remaining, int64_t deadline)
{
    const uint8_t *next = data;
    while (remaining) {
        if (!stream_running() || stream_now() >= deadline) return false;
        int n = stream_write(fd, next, remaining);
        if (n < 0 || (size_t)n > remaining) return false;
        next += n;
        remaining -= n;
    }
    return true;
}

bool stream_header(stream_t *stream)
{
    static const char header[] =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: multipart/x-mixed-replace; boundary=rover-frame\r\n"
        "Cache-Control: no-store\r\nConnection: close\r\n\r\n";
    return write_all(stream->fd, header, sizeof(header) - 1, stream_now() + SEND_TIMEOUT_US);
}

frame_result_t stream_frame(stream_t *stream)
{
    probe_frame_t frame = board_acquire();
    frame_result_t result = CAPTURE_ERROR;
    if (!stream_running()) {
        result = STOP_REQUESTED;
    } else if (frame.handle) {
        size_t n = frame.length;
        const uint8_t *p = frame.data;
        result = INVALID_FRAME;
        if (p && frame.jpeg && frame.external && frame.width == FRAME_WIDTH &&
            frame.height == FRAME_HEIGHT && n >= 5 && p[0] == 0xff && p[1] == 0xd8 &&
            p[n - 2] == 0xff && p[n - 1] == 0xd9) {
            if (frame.timestamp_us > stream->last_us) {
                ++stream->fresh;
                stream->last_us = frame.timestamp_us;
            } else {
                ++stream->stale;
            }
            char part[96];
            int size = snprintf(part, sizeof(part),
                "--rover-frame\r\nContent-Type: image/jpeg\r\nContent-Length: %zu\r\n\r\n", n);
            int64_t start = stream_now();
            int64_t deadline = start + SEND_TIMEOUT_US;
            bool sent = size > 0 && (size_t)size < sizeof(part) &&
                        write_all(stream->fd, part, size, deadline) &&
                        write_all(stream->fd, p, n, deadline) &&
                        write_all(stream->fd, "\r\n", 2, deadline);
            unsigned duration = stream_now() - start;
            if (duration > stream->max_write_us) stream->max_write_us = duration;
            if (sent) {
                ++stream->sent;
                stream->bytes += n;
                result = FRAME_SENT;
            } else {
                result = stream_running() ? SEND_ERROR : STOP_REQUESTED;
            }
        }
    }
    if (frame.handle) board_return(frame.handle);
    if (result != FRAME_SENT && result != STOP_REQUESTED) ++stream->errors;
    return result;
}
