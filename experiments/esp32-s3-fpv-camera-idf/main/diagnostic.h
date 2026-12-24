#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    WAITING, REQUESTED, OFF, INITIALIZING, IDLE, ACTIVE, DRAINING, PAUSED, DONE, FAILED
} phase_t;
typedef enum { PENDING, READY, STOPPED, UNAVAILABLE, ERROR_CAMERA } worker_t;
typedef struct {
    unsigned fresh, stale, errors, bytes, min_bytes, max_bytes, max_gap_us;
    unsigned wake_ms[2];
} counts_t;
typedef struct {
    phase_t phase;
    worker_t worker;
    int64_t entered, since, next_report, last_frame;
    counts_t counts;
} run_t;
typedef struct {
    phase_t previous, current;
    bool report;
    unsigned elapsed_ms, window_ms;
    counts_t counts;
} snapshot_t;
typedef struct {
    int64_t timestamp;
    unsigned bytes;
} sample_t;

const char *phase_name(phase_t phase);
bool accept_start(run_t *run, unsigned stations);
int probe_body(char *body, size_t capacity, unsigned boot, phase_t phase);
sample_t release_sample(void *handle, int64_t timestamp, unsigned bytes, void (*release)(void *));
void record_sample(run_t *run, sample_t sample, int64_t now);
snapshot_t advance(run_t *run, int64_t now);
worker_t stop_receiver(void (*stop)(void), bool (*verify)(void));
const char *pause_status(worker_t result);
