#include "stream.h"
#include <assert.h>
#include <limits.h>
#include <string.h>

static uint8_t jpeg[] = {0xff, 0xd8, 0, 0x80, 0xff, 0xd9};
static const char header[] =
    "HTTP/1.1 200 OK\r\nContent-Type: multipart/x-mixed-replace; boundary=rover-frame\r\n"
    "Cache-Control: no-store\r\nConnection: close\r\n\r\n";
static const char part[] =
    "--rover-frame\r\nContent-Type: image/jpeg\r\nContent-Length: 6\r\n\r\n"
    "\xff\xd8\x00\x80\xff\xd9\r\n";
static uint8_t wire[1024];
static int64_t now, step;
static size_t used, fail_at;
static unsigned acquired, returned;
static bool stalled, disconnect, cancel_on_get;
static probe_frame_t frame;

int64_t stream_now(void) { return now; }

int stream_write(int fd, const void *data, size_t size)
{
    assert(fd == 7);
    now += step;
    if (disconnect) stream_disconnect();
    if (stalled) return 0;
    if (used == fail_at) return -1;
    // Short writes even for the part delimiter.
    if (size > 2) size = 2;
    if (size > fail_at - used) size = fail_at - used;
    assert(used + size <= sizeof(wire));
    memcpy(wire + used, data, size);
    used += size;
    return (int)size;
}

probe_frame_t board_acquire(void)
{
    assert(acquired == returned);
    if (frame.handle) ++acquired;
    if (cancel_on_get) assert(stream_stop(42));
    return frame;
}

void board_return(void *handle)
{
    assert(handle == jpeg && acquired == returned + 1);
    ++returned;
}

static stream_t start(void)
{
    assert(stream_claim(42));
    assert(!stream_claim(43) && !stream_stop(43) && stream_running());
    frame = (probe_frame_t){.handle = jpeg, .data = jpeg, .length = sizeof(jpeg),
        .width = 640, .height = 480, .external = true, .jpeg = true, .timestamp_us = 10};
    stalled = disconnect = cancel_on_get = false;
    used = acquired = returned = now = 0;
    step = 1;
    fail_at = SIZE_MAX;
    return (stream_t){.fd = 7};
}

int main(void)
{
    assert(!stream_claim(0) && !stream_claim(UINT_MAX));
    stream_t s = start();
    assert(stream_header(&s));
    assert(used == sizeof(header)-1 && !memcmp(wire, header, used));
    assert(stream_frame(&s) == FRAME_SENT && s.fresh == 1 && s.sent == 1);
    assert(!stream_claim(99) && !stream_stop(99));
    assert(stream_frame(&s) == FRAME_SENT && s.stale == 1 && s.fresh == 1);
    assert(s.sent == 2 && s.bytes == 12 && returned == 2 && !s.errors);
    assert(used == sizeof(header)-1 + 2*(sizeof(part)-1));
    assert(!memcmp(wire + sizeof(header)-1, part, sizeof(part)-1));
    assert(!memcmp(wire + used - (sizeof(part)-1), part, sizeof(part)-1));
    assert(stream_stop(42) && !stream_running() && !stream_claim(43));
    stream_release();

    // Interrupt at every offset, including both bytes of the closing CRLF.
    for (size_t i = 0; i < sizeof(part)-1; ++i) {
        s = start();
        fail_at = i;
        assert(stream_frame(&s) == SEND_ERROR);
        assert(s.fresh == 1 && !s.sent && !s.bytes && s.errors == 1);
        assert(returned == 1 && used == i);
        stream_release();
    }
    s = start();
    stalled = true;
    step = 100000;
    assert(!stream_header(&s) && now == 3000000 && !acquired);
    stream_release();
    s = start();
    stalled = true;
    step = 100000;
    assert(stream_frame(&s) == SEND_ERROR && returned == 1 && !s.sent);
    assert(s.max_write_us == 3000000);
    stream_release();
    s = start();
    step = 100000;
    assert(stream_frame(&s) == SEND_ERROR && returned == 1 && used > 0 && !s.sent);
    stream_release();
    s = start();
    cancel_on_get = true;
    assert(stream_frame(&s) == STOP_REQUESTED && returned == 1 && !used);
    stream_release();
    s = start();
    disconnect = true;
    assert(stream_frame(&s) == STOP_REQUESTED && returned == 1 && !s.sent);
    assert(!stream_running() && !stream_claim(9));
    stream_release();
    s = start();
    frame.handle = NULL;
    assert(stream_frame(&s) == CAPTURE_ERROR && !returned);
    stream_release();
    s = start();
    frame.length--;
    assert(stream_frame(&s) == INVALID_FRAME && returned == 1 && !used);
    stream_release();
    s = start();
    frame.data = NULL;
    assert(stream_frame(&s) == INVALID_FRAME && returned == 1 && !used);
    stream_release();
}
