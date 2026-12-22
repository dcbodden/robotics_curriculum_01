#pragma once
#include <stdint.h>

namespace diagnostic {
enum Phase { Waiting, Requested, Off, Initializing, Idle, Active, Draining, Done, Failed };
inline const char* name(Phase phase) {
  static const char* const names[] = {
    "waiting", "requested", "off", "initializing", "idle", "active", "draining", "done", "failed"
  };
  return names[phase];
}

constexpr uint32_t durationMs = 60000;
constexpr uint32_t workerTimeoutMs = 10000;

enum Worker { Pending, Ready, Error, Stopped };

inline Phase next(Phase phase, uint32_t elapsed, Worker worker) {
  switch (phase) {
    case Requested: return Off;
    case Off: return elapsed >= durationMs ? Initializing : Off;
    case Initializing:
      if (worker == Ready) return Idle;
      return worker == Error || elapsed >= workerTimeoutMs ? Failed : Initializing;
    case Idle: return elapsed >= durationMs ? Active : Idle;
    case Active: return elapsed >= durationMs ? Draining : Active;
    case Draining:
      if (worker == Stopped) return Done;
      return elapsed >= workerTimeoutMs ? Failed : Draining;
    default: return phase;
  }
}

template<class Log, class Start>
bool startup(Log& log, unsigned boot, const char* error, Start start) {
  log.printf("firmware=camera-diagnostics version=1 boot=%08x\n", boot);
  if (*error) {
    log.printf("boot=%08x FAIL stage=credentials\n", boot);
    return false;
  }
  return start();
}
}  // namespace diagnostic
