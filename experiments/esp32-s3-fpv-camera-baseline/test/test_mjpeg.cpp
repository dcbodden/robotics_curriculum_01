#include "mjpeg.h"
#include <cassert>
#include <string>

int main() {
  const uint8_t jpeg[] = {0xff, 0xd8, 0, 1, 0xff, 0xd9};
  std::string wire;
  auto append = [&](const void* data, size_t length) {
    wire.append(static_cast<const char*>(data), length);
    return true;
  };
  assert(!sendJpeg(nullptr, 0, append));
  assert(sendJpeg(jpeg, sizeof(jpeg), append));
  assert(sendJpeg(jpeg, sizeof(jpeg), append));
  const std::string part = "--rover-frame\r\nContent-Type: image/jpeg\r\n"
                           "Content-Length: 6\r\n\r\n" +
                           std::string(reinterpret_cast<const char*>(jpeg), sizeof(jpeg)) + "\r\n";
  assert(std::string(streamType) == "multipart/x-mixed-replace; boundary=rover-frame");
  assert(wire == part + part);

  for (int fail = 1; fail <= 3; ++fail) {
    int calls = 0;
    auto interrupted = [&](const void*, size_t) { return ++calls != fail; };
    assert(!sendJpeg(jpeg, sizeof(jpeg), interrupted));
    assert(calls == fail);
  }
}
