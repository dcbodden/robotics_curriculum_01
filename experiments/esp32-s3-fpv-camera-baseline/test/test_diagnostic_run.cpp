#include <cassert>
#include <cstdio>
#include <string>
#include "diagnostic_run.h"

struct Log {
  std::string output;
  void printf(const char* format, unsigned boot) {
    char buffer[128];
    snprintf(buffer, sizeof(buffer), format, boot);
    output += buffer;
  }
};

int main() {
  using namespace diagnostic;
  Log log;
  int calls = 0;
  auto start = [&]() { ++calls; return true; };
  for (const char* reason : {"missing", "invalid_file", "invalid_ssid", "invalid_passphrase", "private-value"}) {
    assert(!startup(log, 42, reason, start));
  }
  assert(calls == 0);
  assert(log.output.find("private-value") == std::string::npos);
  assert(log.output.find("boot=0000002a FAIL stage=credentials") != std::string::npos);
  assert(startup(log, 43, "", start) && calls == 1);
  assert(log.output.find("firmware=camera-diagnostics version=1 boot=0000002b") != std::string::npos);
  assert(!startup(log, 44, "", [](){return false;}));

  assert(next(Waiting, 999999, Pending) == Waiting);
  assert(next(Requested, 0, Pending) == Off);
  assert(next(Off, 59999, Pending) == Off);
  assert(next(Off, 60000, Pending) == Initializing);
  assert(next(Initializing, 750, Ready) == Idle);
  assert(next(Initializing, 750, Error) == Failed);
  assert(next(Initializing, 10000, Pending) == Failed);
  assert(next(Idle, 59999, Ready) == Idle);
  assert(next(Idle, 60000, Ready) == Active);
  assert(next(Active, 59999, Ready) == Active);
  assert(next(Active, 60000, Ready) == Draining);
  assert(next(Draining, 500, Ready) == Draining);
  assert(next(Draining, 10000, Ready) == Failed);
  assert(next(Draining, 500, Stopped) == Done);
  assert(next(Done, 999999, Stopped) == Done);
  assert(next(Failed, 999999, Ready) == Failed);
}
