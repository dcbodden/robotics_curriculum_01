#include <cassert>
#include <initializer_list>
#include <sys/time.h>
#include "sensor_trial.h"

using namespace sensor_trial;

struct Fake {
  bool present = true, writable = true, stuck = false;
  int value = awake, writes = 0;
  uint32_t ms = 0, latency = 8;
  bool available() { return present; }
  int read() { return value; }
  bool write(int bits) {
    assert(bits == 0 || bits == standby);
    ++writes;
    ms += latency;
    if (!stuck && writable) value = (value & ~standby) | bits;
    return writable;
  }
  uint32_t now() { return ms; }
  void wait(uint32_t delta) { ms += delta; }
};

void pairArm(bool b) {
  Fake device;
  assert(advance(Requested, 0, Pending) == Off);
  assert(advance(Off, durationMs, Pending) == Initializing);
  assert(advance(Initializing, 1, Ready) == Idle);
  assert(advance(Idle, durationMs, Ready) == Active);
  assert(advance(Active, durationMs, Ready) == Draining);
  assert(advance(Draining, 10, Ready) == Draining);
  assert(transition(device, b, true));
  assert(device.ms == settleMs && device.value == (b ? 0x42 : 2));
  assert(advance(Draining, settleMs, Parked) == Paused);
  assert(advance(Paused, 59999, Parked) == Paused);
  assert(advance(Paused, 60000, Parked) == Waking);
  assert(pauseVerified(b, 1600, b ? 1600 : 2400));
  assert(transition(device, b, false));
  assert(device.ms == 2 * settleMs && device.value == awake);
  assert(device.writes == (b ? 2 : 0));
  assert(advance(Waking, settleMs, Awake) == Recovery);
  assert(advance(Recovery, 59999, Awake) == Recovery);
  assert(advance(Recovery, 60000, Awake) == Finishing);
  assert(advance(Finishing, 50, Awake) == Finishing);
  assert(advance(Finishing, 55, Stopped) == Done);
}

void failures() {
  for (Phase phase : {Initializing, Draining, Waking, Finishing}) {
    assert(advance(phase, workerTimeoutMs, Pending) == Failed);
    assert(advance(phase, 1, Error) == Failed);
  }
  assert(advance(Failed, 0, Stopped) == Failed);
  Fake d;
  d.present = false;
  assert(!transition(d, false, true) && !transition(d, true, true));
  d.present = true;
  for (int bad : {-1, 0, 0x42, 0x82, 0xff}) {
    d.value = bad;
    assert(!transition(d, true, true) && !d.writes);
  }
  d.value = awake;
  d.writable = false;
  assert(!transition(d, true, true));
  d.writable = true;
  d.stuck = true;
  assert(!transition(d, true, true));
  d.stuck = false;
  assert(transition(d, true, true));
  d.stuck = true;
  assert(!transition(d, true, false));
  d.stuck = false;
  d.latency = settleMs + 1;
  assert(!transition(d, true, false));
  assert(!pauseVerified(true, -1, -1));
  assert(!pauseVerified(true, 0, 0));
  assert(!pauseVerified(true, 100, 101));
  assert(!pauseVerified(false, 100, 99));
  assert(!pauseVerified(false, 100, 101));
}

struct Frame {
  timeval timestamp;
  unsigned char* buf;
  unsigned len, width, height;
  int format;
};

void recovery() {
  unsigned char jpeg[] = {0xff, 0xd8, 1, 0xff, 0xd9};
  int returns = 0;
  bool decodes = true;
  auto release = [&](Frame* f) { ++returns; f->timestamp = {}; f->buf = nullptr; };
  auto decode = [&](const Frame& f) { assert(f.buf); return decodes; };
  Progress progress(100);
  auto consume = [&](Frame* frame) {
    int before = returns;
    Sample s = jpegSample(frame, release, 1, decode);
    assert(returns == before + (frame ? 1 : 0));
    progress.observe(s, 500);
  };
  consume(nullptr);
  Frame f{{0, 101}, nullptr, 0, 640, 480, 1};
  consume(&f);
  auto send = [&](int us) {
    f = {{0, us}, jpeg, sizeof(jpeg), 640, 480, 1};
    consume(&f);
  };
  send(99);
  send(100);
  send(501);
  decodes = false;
  send(120);
  decodes = true;
  jpeg[4] = 0;
  send(130);
  jpeg[4] = 0xd9;
  assert(!progress.fresh);
  send(200);
  send(200);
  send(199);
  assert(progress.fresh == 1 && !progress.verified(100, 150));
  send(300);
  assert(progress.verified(100, 150) && progress.lastUs == 300);
  assert(!progress.verified(-1, 150) && !progress.verified(100, 100));
}

int main() {
  pairArm(false);
  pairArm(true);
  failures();
  recovery();
}
