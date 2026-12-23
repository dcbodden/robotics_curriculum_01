#pragma once
#include "diagnostic_metrics.h"
#include "diagnostic_run.h"

namespace sensor_trial {
using namespace diagnostic;
constexpr int control = 0x3008, standby = 0x40, awake = 0x02;
constexpr uint32_t settleMs = 500;

inline Phase advance(Phase phase, uint32_t elapsed, Worker worker) {
  if (phase == Failed || phase == Done) return phase;
  if (worker == Error) return Failed;
  switch (phase) {
    case Initializing:
    case Draining:
    case Waking:
    case Finishing:
      if (elapsed >= workerTimeoutMs) return Failed;
      if (phase == Draining && worker == Parked) return Paused;
      if (phase == Waking && worker == Awake) return Recovery;
      if (phase == Finishing && worker == Stopped) return Done;
      return phase == Initializing && worker == Ready ? Idle : phase;
    case Paused: return elapsed >= durationMs ? Waking : Paused;
    case Recovery: return elapsed >= durationMs ? Finishing : Recovery;
    default: return next(phase, elapsed, worker);
  }
}

// The pinned startup sequence ends at 0x02. Reject unexpected reads,
// including zero, bus errors and reset, before touching the standby bit.
template<class Device>
bool transition(Device& device, bool armB, bool entering) {
  const int paused = armB ? awake | standby : awake;
  const int before = entering ? awake : paused;
  const int after = entering ? paused : awake;
  const uint32_t start = device.now();
  if (!device.available() || device.read() != before) return false;
  if (armB && !device.write(after & standby)) return false;
  const uint32_t elapsed = device.now() - start;
  if (elapsed > settleMs) return false;
  device.wait(settleMs - elapsed);
  return device.read() == after;
}

// Counter is cumulative across one boot. Require a working reference
// before accepting silence. Regressions and unavailable counts fail closed.
inline bool pauseVerified(bool armB, int before, int after) {
  return before >= 2 && after >= before &&
         (armB ? after == before : after - before >= int(durationMs / 1000));
}

template<class Frame, class Release, class Check>
Sample jpegSample(Frame* frame, Release release, int jpegFormat, Check check) {
  if (!frame) return {0, 0};
  const auto* b = frame->buf;
  const auto n = frame->len;
  const bool valid = frame->format == jpegFormat && frame->width == 640 &&
      frame->height == 480 && b && n > 4 && b[0] == 0xff && b[1] == 0xd8 &&
      b[n-2] == 0xff && b[n-1] == 0xd9 && check(*frame);
  Sample sample = takeSample(frame, release);
  if (!valid) sample.bytes = 0;
  return sample;
}

struct Progress {
  int64_t lastUs;
  unsigned fresh = 0;
  explicit Progress(int64_t start) : lastUs(start) {}
  void observe(Sample s, int64_t now) {
    if (s.bytes && s.timestampUs > lastUs && s.timestampUs <= now) {
      lastUs = s.timestampUs;
      ++fresh;
    }
  }
  bool verified(int before, int after) const {
    return fresh >= 2 && before >= 0 && after >= before + 2;
  }
};
}  // namespace sensor_trial
