#include "bringup.h"
#include <cassert>
#include <cstdio>
#include <string>

struct Log {
  std::string text;
  void println(const char* line) { text += std::string(line) + "\n"; }

  template <class... Args>
  void printf(const char* format, Args... args) {
    char line[128];
    std::snprintf(line, sizeof(line), format, args...);
    text += line;
  }
};

struct Board {
  uint32_t flash = 16777216, psram = 8388608;
  int error = 0;
  unsigned pid = 0x3660;
  bool available = true, decoded = true;
  int starts = 0, captures = 0, returns = 0;

  struct Frame {
    unsigned width = 640, height = 480, len = 4;
    uint8_t buf[4] = {0xff, 0xd8, 0xff, 0xd9};
  } frame;

  uint32_t flashBytes() { return flash; }
  uint32_t psramBytes() { return psram; }
  int beginCamera() { ++starts; return error; }
  unsigned sensorId() { return pid; }
  Frame* capture() { ++captures; return available ? &frame : nullptr; }
  bool decodeVga(const Frame&) { return decoded; }
  void release(Frame* f) { assert(f == &frame); ++returns; }
};

void verify(Board board, std::string stage) {
  Log log;
  const bool passed = checkCamera(board, log);
  assert(passed == stage.empty());
  assert(log.text.find("firmware=esp32-s3-fpv-camera-baseline") == 0);
  assert((log.text.find("PASS") != std::string::npos) == passed);
  assert(log.text.find("ready") == std::string::npos);
  if (passed) {
    assert(log.text.find("flash_bytes=16777216 psram_bytes=8388608") != std::string::npos);
    assert(log.text.find("sensor_pid=0x3660") != std::string::npos);
    assert(log.text.find("PASS camera=OV3660 jpeg=640x480") != std::string::npos);
  } else {
    assert(log.text.find("FAIL stage=" + stage + " ") != std::string::npos);
  }
  assert(board.starts == (stage != "memory"));
  assert(board.captures == (passed || stage == "capture" || stage == "jpeg"));
  assert(board.returns == (passed || stage == "jpeg"));
}

int main() {
  verify(Board{}, "");
  Board b;
  b.flash = 8388608;
  verify(b, "memory");
  b = Board{};
  b.psram = 0;
  verify(b, "memory");
  b = Board{};
  b.error = 0x105;
  verify(b, "camera_init");
  b = Board{};
  b.pid = 0;
  verify(b, "sensor");
  b.pid = 0x2642;
  verify(b, "sensor");
  b = Board{};
  b.available = false;
  verify(b, "capture");
  b = Board{};
  b.frame.width = 320;
  verify(b, "jpeg");
  b = Board{};
  b.frame.len = 1;
  verify(b, "jpeg");
  b = Board{};
  b.frame.buf[3] = 0;
  verify(b, "jpeg");
  b = Board{};
  b.decoded = false;
  verify(b, "jpeg");
  std::puts("Camera startup checks passed (1 success, 10 simulated failures)");
}
