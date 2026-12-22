#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

constexpr char streamType[] = "multipart/x-mixed-replace; boundary=rover-frame";

template <class Write>
bool sendJpeg(const uint8_t* bytes, size_t length, Write write) {
  if (!bytes || !length) return false;
  char part[96];
  int size = snprintf(part, sizeof(part),
                      "--rover-frame\r\nContent-Type: image/jpeg\r\n"
                      "Content-Length: %zu\r\n\r\n", length);
  return size > 0 && static_cast<size_t>(size) < sizeof(part) &&
         write(part, size) && write(bytes, length) && write("\r\n", 2);
}
