#pragma once
#include <stdint.h>

namespace diagnostic {
enum Phase { Waiting, Requested, Off, Initializing, Idle, Holding, Active, Draining, Paused, Done, Failed, Waking, Recovery, Finishing };
inline const char* name(Phase phase) {
  static const char* const names[] = {
    "waiting", "requested", "off", "initializing", "idle", "holding", "active", "draining", "paused", "done", "failed", "waking", "recovery", "finishing"
  };
  return names[phase];
}

constexpr uint32_t durationMs = 60000;
constexpr uint32_t workerTimeoutMs = 10000;

enum Worker { Pending, Ready, Released, Error, Stopped, Parked, Awake };

inline Phase next(Phase phase, uint32_t elapsed, Worker worker, bool paired = false, bool pause = false) {
  switch (phase) {
    case Requested: return Off;
    case Off: return elapsed >= durationMs ? Initializing : Off;
    case Initializing:
      if (worker == Ready) return Idle;
      return worker == Error || elapsed >= workerTimeoutMs ? Failed : Initializing;
    case Idle: return elapsed < durationMs ? Idle : (paired ? Holding : Active);
    case Holding:
      if (worker == Released) return Active;
      return worker == Error || elapsed >= 25000 ? Failed : Holding;
    case Active: return elapsed >= durationMs ? Draining : Active;
    case Draining:
      if (worker == Stopped) return pause ? Paused : Done;
      return elapsed >= workerTimeoutMs ? Failed : Draining;
    case Paused: return elapsed >= durationMs ? Done : Paused;
    default: return phase;
  }
}

template<class Log, class Start>
bool startup(Log& log, unsigned boot, const char* error, Start start) {
#ifdef SENSOR_TRIAL
  log.printf("firmware=camera-sensor version=1 boot=%08x\n", boot);
#elif defined(LIGHT_TRIAL)
  log.printf("firmware=camera-light version=1 boot=%08x\n", boot);
#elif defined(LINK_TRIAL)
  log.printf("firmware=camera-link version=2 boot=%08x\n", boot);
#elif defined(MEMORY_TRIAL)
  log.printf("firmware=camera-memory version=2 boot=%08x\n", boot);
#elif defined(RESTART_TRIAL)
  log.printf("firmware=reference-camera-pairs version=1 boot=%08x\n", boot);
#else
  log.printf("firmware=camera-diagnostics version=2 boot=%08x\n", boot);
#endif
  if (*error) {
    log.printf("boot=%08x FAIL stage=credentials\n", boot);
    return false;
  }
  return start();
}
}  // namespace diagnostic
