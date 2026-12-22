#pragma once
#include <stdint.h>

namespace diagnostic {
constexpr uint32_t holdMs = 10000;

// The consumer is the sole owner. No logging or HTTP calls during the hold.
template<class Camera>
bool compareRestart(Camera& camera, bool restart, uint32_t& heldMs) {
  auto* first = camera.get();
  if (!first) return false;
  auto* second = camera.get();
  if (!second || second == first) {
    camera.give(first);
    return false;
  }
  const uint32_t start = camera.now();
  camera.waitUntil(start, holdMs / 2);
  if (restart) camera.stop();
  camera.waitUntil(start, holdMs);
  heldMs = camera.now() - start;
  camera.give(first);
  camera.give(second);
  if (restart) camera.start();
  return true;
}
}  // namespace diagnostic
