#include "diagnostic.h"
#include <stdio.h>

enum { SECOND = 1000000, WINDOW = 60 * SECOND, TIMEOUT = 10 * SECOND };

const char *phase_name(phase_t phase)
{
    static const char *const names[] = {
        "waiting", "requested", "off", "initializing", "idle", "active",
        "draining", "paused", "done", "failed"
    };
    return names[phase];
}

bool accept_start(run_t *run, unsigned stations)
{
    if (run->phase != WAITING || stations != 1) return false;
    run->phase = REQUESTED;
    return true;
}

int probe_body(char *body, size_t capacity, unsigned boot, phase_t phase)
{
    return snprintf(body, capacity, "<h1>Diagnostic profile</h1>channel=1 boot=%08x phase=%s%s",
                    boot, phase_name(phase), phase == WAITING ?
                    "<form method=post action=/start><button>Start test</button></form> link_trial=1" : "");
}

// Copy only metadata out of the driver. Never hold a frame while locking or logging.
sample_t release_sample(void *handle, int64_t timestamp, unsigned bytes, void (*release)(void *))
{
    if (!handle) return (sample_t){0};
    release(handle);
    return (sample_t){timestamp, bytes};
}

static void gap(run_t *run, int64_t now)
{
    int64_t delta = now - run->last_frame;
    if (delta > run->counts.max_gap_us) run->counts.max_gap_us = (unsigned)delta;
}

void record_sample(run_t *run, sample_t sample, int64_t now)
{
    if (run->phase != ACTIVE || now - run->entered >= WINDOW) return;
    counts_t *c = &run->counts;
    if (!sample.bytes || sample.timestamp > now) {
        ++c->errors;
    } else if (sample.timestamp <= run->last_frame) {
        ++c->stale;
    } else {
        gap(run, sample.timestamp);
        run->last_frame = sample.timestamp;
        if (!c->fresh || sample.bytes < c->min_bytes) c->min_bytes = sample.bytes;
        if (sample.bytes > c->max_bytes) c->max_bytes = sample.bytes;
        c->bytes += sample.bytes;
        ++c->fresh;
    }
}

static phase_t next(const run_t *run, int64_t elapsed)
{
    switch (run->phase) {
    case REQUESTED: return OFF;
    case OFF: return elapsed >= WINDOW ? INITIALIZING : OFF;
    case INITIALIZING:
        if (elapsed >= TIMEOUT || run->worker == ERROR_CAMERA) return FAILED;
        return run->worker == READY ? IDLE : INITIALIZING;
    case IDLE: return elapsed >= WINDOW ? ACTIVE : IDLE;
    case ACTIVE: return elapsed >= WINDOW ? DRAINING : ACTIVE;
    case DRAINING:
        if (elapsed >= TIMEOUT || run->worker == ERROR_CAMERA) return FAILED;
        if (run->worker == UNAVAILABLE) return DONE;
        return run->worker == STOPPED ? PAUSED : DRAINING;
    case PAUSED:
        if (run->worker != STOPPED) return FAILED;
        return elapsed >= WINDOW ? DONE : PAUSED;
    default: return run->phase;
    }
}

snapshot_t advance(run_t *run, int64_t now)
{
    phase_t old = run->phase;
    int64_t elapsed = old == REQUESTED ? 0 : now - run->entered;
    phase_t target = next(run, elapsed);
    snapshot_t out = {.previous = old, .current = target, .elapsed_ms = elapsed / 1000};
    bool measured = old == OFF || old == IDLE || old == ACTIVE || old == PAUSED;
    if (measured && (now >= run->next_report || target != old)) {
        if (old == ACTIVE) gap(run, now);
        out.report = true;
        out.window_ms = (now - run->since) / 1000;
        out.counts = run->counts;
        run->counts = (counts_t){0};
        run->since = now;
        // Report the real interval once, even when a sampling deadline was missed.
        run->next_report = run->entered + (elapsed / SECOND + 1) * SECOND;
    }
    if (target != old) {
        run->phase = target;
        run->entered = run->since = run->last_frame = now;
        run->next_report = now + SECOND;
        run->counts = (counts_t){0};
    }
    return out;
}

worker_t stop_receiver(void (*stop)(void), bool (*verify)(void))
{
    if (!stop || !verify) return UNAVAILABLE;
    stop();
    return verify() ? STOPPED : UNAVAILABLE;
}

const char *pause_status(worker_t result)
{
    return result == STOPPED ? "capture=stopped pause=verified" :
                               "capture=unverified pause=unavailable";
}
