#pragma once
#include <stdint.h>

namespace diagnostic {
struct Sample {
  int64_t timestampUs;
  uint32_t bytes;
};

// Never hold a camera buffer while locking, logging or checking the phase.
// Even a request that finishes during drain returns its buffer here.
template<class Frame, class Release>
Sample takeSample(Frame* frame, Release release) {
  if (!frame) return {0, 0};
  Sample sample{int64_t(frame->timestamp.tv_sec) * 1000000 + frame->timestamp.tv_usec,
                frame->buf ? uint32_t(frame->len) : 0};
  release(frame);
  return sample;
}

struct Window {
  uint32_t fresh = 0, stale = 0, errors = 0;
  uint32_t bytes = 0, minBytes = 0, maxBytes = 0;
  uint32_t maxGapUs = 0;
#ifdef LIGHT_TRIAL
  uint32_t intervals = 0, intervalSumUs = 0, minIntervalUs = 0, maxIntervalUs = 0;
#endif
  uint32_t wakeMs[2] = {};
  uint32_t elapsedMs = 0;

  double fps() const { return elapsedMs ? fresh * 1000.0 / elapsedMs : 0; }
};

class Metrics {
  Window counts;
  int64_t lastUs = 0;
#ifdef LIGHT_TRIAL
  bool haveFrame = false;
#endif
  uint32_t since = 0;

  void observeGap(int64_t timestampUs) {
    if (timestampUs - lastUs > counts.maxGapUs)
      counts.maxGapUs = uint32_t(timestampUs - lastUs);
  }

 public:
  void begin(uint32_t now, int64_t startUs) {
    counts = {};
    since = now;
    lastUs = startUs;
#ifdef LIGHT_TRIAL
    haveFrame = false;
#endif
  }

  void wake(unsigned core, uint32_t ms) {
    if (ms > counts.wakeMs[core]) counts.wakeMs[core] = ms;
  }

  void record(Sample sample) {
    if (!sample.bytes) {
      ++counts.errors;
    } else if (sample.timestampUs <= lastUs) {
      ++counts.stale;
    } else {
#ifdef LIGHT_TRIAL
      // Count only completed frame-to-frame intervals, even across snapshots.
      if (haveFrame) {
        const auto dt = uint32_t(sample.timestampUs - lastUs);
        if (!counts.intervals || dt < counts.minIntervalUs) counts.minIntervalUs = dt;
        if (dt > counts.maxIntervalUs) counts.maxIntervalUs = dt;
        counts.intervalSumUs += dt;
        ++counts.intervals;
      }
      haveFrame = true;
#endif
      observeGap(sample.timestampUs);
      lastUs = sample.timestampUs;
      if (!counts.fresh || sample.bytes < counts.minBytes) counts.minBytes = sample.bytes;
      if (sample.bytes > counts.maxBytes) counts.maxBytes = sample.bytes;
      counts.bytes += sample.bytes;
      ++counts.fresh;
    }
  }

  Window snapshot(uint32_t now, int64_t nowUs, bool active) {
    // Include the open gap even when the driver is still blocked.
    if (active) observeGap(nowUs);
    counts.elapsedMs = now - since;
    Window result = counts;
    counts = {};
    since = now;
    return result;
  }
};
}  // namespace diagnostic
