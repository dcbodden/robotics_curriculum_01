#include "diagnostic.h"
#include <assert.h>
#include <string.h>

enum { SECOND = 1000000, WINDOW = 60 * SECOND };

static void stalled_client(void)
{
    run_t r = {0};
    char body[256];
    int n = probe_body(body, sizeof(body), 0xabc, r.phase);
    assert(n > 0 && n < (int)sizeof(body));
    assert(strstr(body, "boot=00000abc phase=waiting") && strstr(body, " link_trial=1"));
    assert(!accept_start(&r, 0) && !accept_start(&r, 2));
    assert(accept_start(&r, 1) && !accept_start(&r, 1));
    // No further HTTP calls. Initialization and drain consume separate time.
    unsigned reports = 0;
    for (int64_t t = 0; t <= 4 * WINDOW + 750000; t += 5000) {
        if (t == WINDOW + 500000) r.worker = READY;
        if (t == 3 * WINDOW + 750000) r.worker = STOPPED;
        snapshot_t s = advance(&r, t);
        phase_t expected = t < WINDOW ? OFF : t < WINDOW + 500000 ? INITIALIZING :
            t < 2 * WINDOW + 500000 ? IDLE : t < 3 * WINDOW + 500000 ? ACTIVE :
            t < 3 * WINDOW + 750000 ? DRAINING : t < 4 * WINDOW + 750000 ? PAUSED : DONE;
        assert(s.current == expected);
        if (s.report) {
            ++reports;
            assert(s.window_ms == 1000);
            if (s.previous == ACTIVE) assert(s.counts.max_gap_us == s.elapsed_ms * 1000);
            if (s.previous != s.current) assert(s.elapsed_ms == 60000);
        }
    }
    assert(reports == 240 && !accept_start(&r, 1));
    probe_body(body, sizeof(body), 0xabc, r.phase);
    assert(strstr(body, "phase=done") && !strstr(body, "link_trial"));
}

static unsigned returns;
static void release(void *frame)
{
    assert(frame == &returns);
    ++returns;
}

static void samples(void)
{
    run_t r = {.phase = IDLE};
    assert(advance(&r, WINDOW).current == ACTIVE);
    record_sample(&r, release_sample(NULL, 0, 0, release), WINDOW);
    record_sample(&r, release_sample(&returns, WINDOW - 1, 55, release), WINDOW);
    record_sample(&r, release_sample(&returns, WINDOW, 55, release), WINDOW);
    record_sample(&r, release_sample(&returns, WINDOW + 2, 55, release), WINDOW + 1);
    record_sample(&r, release_sample(&returns, WINDOW + 3, 0, release), WINDOW + 4);
    record_sample(&r, release_sample(&returns, WINDOW + 100, 50, release), WINDOW + 200);
    record_sample(&r, release_sample(&returns, WINDOW + 300, 20, release), WINDOW + 400);
    snapshot_t s = advance(&r, WINDOW + 2500000);
    assert(s.report && s.window_ms == 2500 && !advance(&r, WINDOW + 2500001).report);
    assert(s.counts.errors == 3 && s.counts.stale == 2 && s.counts.fresh == 2);
    assert(s.counts.bytes == 70 && s.counts.min_bytes == 20 && s.counts.max_bytes == 50);
    assert(s.counts.max_gap_us == 2500000 - 300 && returns == 6);
    record_sample(&r, release_sample(&returns, WINDOW + 300, 20, release), WINDOW + 2600000);
    record_sample(&r, release_sample(&returns, 2 * WINDOW - 1, 20, release), 2 * WINDOW);
    s = advance(&r, 2 * WINDOW);
    assert(s.current == DRAINING && s.counts.stale == 1 && !s.counts.fresh);
    // An in-flight get completes after the deadline, before worker acknowledgement.
    record_sample(&r, release_sample(&returns, 2 * WINDOW, 20, release), 2 * WINDOW + 1);
    assert(returns == 9 && !r.counts.fresh && advance(&r, 2 * WINDOW + 2).current == DRAINING);
}

static unsigned stops;
static void stop(void) { ++stops; }
static bool verified(void) { return true; }
static bool running(void) { return false; }

static void failures(void)
{
    assert(stop_receiver(NULL, verified) == UNAVAILABLE && stops == 0);
    run_t r = {.phase = DRAINING, .worker = stop_receiver(stop, running)};
    assert(stops == 1 && strstr(pause_status(r.worker), "pause=unavailable"));
    assert(advance(&r, 1).current == DONE);
    r = (run_t){.phase = DRAINING, .worker = stop_receiver(stop, verified)};
    assert(stops == 2 && strstr(pause_status(r.worker), "pause=verified"));
    assert(advance(&r, 1).current == PAUSED);
    r.worker = UNAVAILABLE;
    assert(advance(&r, 2).current == FAILED && !accept_start(&r, 1));
    r = (run_t){.phase = INITIALIZING, .worker = ERROR_CAMERA};
    assert(advance(&r, 1).current == FAILED);
    r = (run_t){.phase = INITIALIZING};
    assert(advance(&r, 10 * SECOND).current == FAILED);
    r = (run_t){.phase = DRAINING, .worker = READY};
    assert(advance(&r, 10 * SECOND).current == FAILED);
}

int main(void)
{
    stalled_client();
    samples();
    failures();
}
