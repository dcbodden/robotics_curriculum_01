#include <cassert>
#include <string>
#include "diagnostic_run.h"
#include "restart_trial.h"

struct Fake {
  int frames[2] = {};
  int available = 2;
  int calls = 0;
  uint32_t clock = UINT32_MAX - 100;
  std::string events;

  int* get() { return calls < available ? &frames[calls++] : nullptr; }
  void give(int* f) { assert(++*f == 1); events += 'g'; }
  void stop() { events += 'p'; clock += 3; }
  void start() { events += 's'; }
  uint32_t now() { return clock; }
  void waitUntil(uint32_t start, uint32_t offset) {
    assert(clock - start <= offset);
    clock = start + offset;
    events += 'w';
  }
};

int main() {
  using namespace diagnostic;
  uint32_t held = 0;
  for (bool restart : {false, true}) {
    Fake camera;
    assert(compareRestart(camera, restart, held));
    assert(held == 10000);
    assert(camera.events == (restart ? "wpwggs" : "wwgg"));
    assert(camera.frames[0] == 1 && camera.frames[1] == 1);
    for (int count : {0, 1}) {
      Fake partial;
      partial.available = count;
      assert(!compareRestart(partial, restart, held));
      assert(partial.events == (count ? "g" : ""));
    }
  }
  assert(next(Idle, 60000, Ready, true) == Holding);
  assert(next(Holding, 10000, Ready, true) == Holding);
  assert(next(Holding, 10050, Released, true) == Active);
  assert(next(Holding, 25000, Ready, true) == Failed);
  assert(next(Holding, 9000, Error, true) == Failed);
  assert(next(Active, 59999, Released, true) == Active);
  assert(next(Active, 60000, Released, true) == Draining);
  assert(next(Draining, 5, Stopped, true) == Done);
}
