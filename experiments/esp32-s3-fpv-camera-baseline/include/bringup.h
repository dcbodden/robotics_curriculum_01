#pragma once

#include <stdint.h>

// The host test supplies a simulated board and serial log.
template <class Board, class Log>
bool checkCamera(Board& board, Log& log) {
  log.println("firmware=esp32-s3-fpv-camera-baseline version=0.4.1-r7");
  const uint32_t flash = board.flashBytes();
  const uint32_t psram = board.psramBytes();
  log.printf("flash_bytes=%lu psram_bytes=%lu\n",
             static_cast<unsigned long>(flash), static_cast<unsigned long>(psram));
  if (flash != 16 * 1024 * 1024 || psram != 8 * 1024 * 1024) {
    log.println("FAIL stage=memory expected=N16R8");
    return false;
  }

  const int error = board.beginCamera();
  if (error != 0) {
    log.printf("FAIL stage=camera_init error=0x%X\n", static_cast<unsigned>(error));
    return false;
  }

  const unsigned pid = board.sensorId();
  log.printf("sensor_pid=0x%04X\n", pid);
  if (pid != 0x3660) {
    log.println("FAIL stage=sensor expected=OV3660");
    return false;
  }

  auto* frame = board.capture();
  if (!frame) {
    log.println("FAIL stage=capture no_frame");
    return false;
  }

  log.printf("frame=%ux%u bytes=%u\n", static_cast<unsigned>(frame->width),
             static_cast<unsigned>(frame->height), static_cast<unsigned>(frame->len));
  const auto* data = frame->buf;
  const auto size = frame->len;
  const bool valid = frame->width == 640 && frame->height == 480 &&
                     data && size >= 4 && data[0] == 0xff && data[1] == 0xd8 &&
                     data[size - 2] == 0xff && data[size - 1] == 0xd9 &&
                     board.decodeVga(*frame);
  board.release(frame);
  if (!valid) {
    log.println("FAIL stage=jpeg expected=640x480");
    return false;
  }

  log.println("PASS camera=OV3660 jpeg=640x480");
  return true;
}
