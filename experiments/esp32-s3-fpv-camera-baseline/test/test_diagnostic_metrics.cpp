#define LIGHT_TRIAL
#include <cassert>
#include <cstdio>
#include <sys/time.h>
#include "diagnostic_metrics.h"

using namespace diagnostic;

struct Frame {
  timeval timestamp;
  const char* buf;
  unsigned len;
  unsigned returns;
};

int main() {
  Metrics metrics;
  metrics.begin(0, 0);
  assert(Window{}.fps() == 0);
  metrics.wake(0, 12);
  metrics.wake(0, 10);
  metrics.wake(1, 21);
  Window w = metrics.snapshot(1000, 1000000, false);
  assert(w.wakeMs[0] == 12 && w.wakeMs[1] == 21);
  assert(w.fps() == 0 && w.maxGapUs == 0 && w.errors == 0);

  metrics.begin(10000, 10000000);
  // Poison the mock on return. No subsequent read may depend on its contents.
  auto release = [](Frame* frame) {
    assert(frame && frame->returns == 0);
    ++frame->returns;
    frame->len = 0;
    frame->timestamp = {};
  };
  auto consume = [&](Frame& frame) {
    Sample sample = takeSample(&frame, release);
    assert(frame.returns == 1);
    metrics.record(sample);
  };
  Frame frames[] = {
    {{9, 900000}, "idle", 500, 0},
    {{10, 100000}, "a", 100, 0},
    {{10, 100000}, "duplicate", 900, 0},
    {{10,  50000}, "backwards", 950, 0},
    {{10, 600000}, "b", 300, 0},
    {{10, 700000}, nullptr, 100, 0},
    {{10, 800000}, "empty", 0, 0}
  };
  for (auto& f : frames) consume(f);
  metrics.record(takeSample<Frame>(nullptr, release));
  w = metrics.snapshot(11000, 11000000, true);
  assert(w.fresh == 2 && w.stale == 3 && w.errors == 3);
  assert(w.intervals == 1 && w.intervalSumUs == 500000);
  assert(w.minIntervalUs == 500000 && w.maxIntervalUs == 500000);
  assert(w.bytes == 400 && w.minBytes == 100 && w.maxBytes == 300);
  assert(w.fps() == 2 && w.maxGapUs == 500000);
  assert(!w.wakeMs[0] && !w.wakeMs[1]);

  Frame duplicate{{10, 600000}, "old", 999, 0};
  consume(duplicate);
  w = metrics.snapshot(12000, 12000000, true);
  assert(!w.fresh && w.stale == 1 && !w.errors && w.maxGapUs == 1400000);
  assert(!w.intervals && !w.intervalSumUs);
  assert(!w.bytes && !w.minBytes && !w.maxBytes && w.fps() == 0);
  w = metrics.snapshot(13000, 13000000, true);
  assert(!w.fresh && !w.stale && w.maxGapUs == 2400000);

  Frame resumed{{14, 200000}, "new", 125, 0};
  consume(resumed);
  w = metrics.snapshot(14250, 14250000, true);
  assert(w.intervals == 1 && w.intervalSumUs == 3600000);
  assert(w.maxGapUs == 3600000 && w.fresh == 1 && w.fps() == 0.8);
  assert(w.minBytes == 125 && w.maxBytes == 125 && w.bytes == 125);

  metrics.begin(14500, 14500000);
  metrics.record({14510000, 100});
  metrics.record({14580000, 100});
  metrics.record({14660000, 100});
  w = metrics.snapshot(14700, 14700000, true);
  assert(w.intervals == 2 && w.intervalSumUs == 150000);
  assert(w.minIntervalUs == 70000 && w.maxIntervalUs == 80000);

  // Discard a late result exactly as the worker does after the phase changes.
  Frame late{{14, 300000}, "late", 800, 0};
  takeSample(&late, release);
  assert(late.returns == 1);
  metrics.begin(UINT32_MAX - 499, 15000000);
  w = metrics.snapshot(500, 16000000, true);
  assert(w.elapsedMs == 1000 && w.maxGapUs == 1000000 && !w.fresh);
  puts("Capture windows, wake gaps and buffer ownership passed");
}
