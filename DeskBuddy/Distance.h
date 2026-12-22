#pragma once
#include <stdint.h>

namespace desk {
enum Zone : uint8_t { Missing, Near, Middle, Far };
struct Reading {
  uint16_t mm;
  Zone zone;
};

constexpr uint16_t usPerCm = 58;
constexpr uint16_t nearEdge = 10 * usPerCm;
constexpr uint16_t farEdge = 30 * usPerCm;
constexpr uint16_t margin = 1 * usPerCm;

// Compare pulse widths before rounding the displayed distance.
inline Zone classify(uint16_t us, Zone previous) {
  if (previous == Missing) return us < nearEdge ? Near : (us < farEdge ? Middle : Far);
  const uint16_t nearLimit = previous == Near ? nearEdge + margin : nearEdge - margin;
  const uint16_t farLimit = previous == Far ? farEdge - margin : farEdge + margin;
  if (us < nearLimit) return Near;
  if (us >= farLimit) return Far;
  return Middle;
}

inline uint16_t median(uint16_t a, uint16_t b, uint16_t c) {
  if (a > b) { uint16_t t = a; a = b; b = t; }
  if (b > c) b = c;
  return a > b ? a : b;
}

class Tracker {
  uint16_t older = 0, last = 0;
  Zone previous = Missing;
public:
  Reading sample(uint32_t echo) {
    if (echo < 2 * usPerCm || echo > 400 * usPerCm) {
      previous = Missing;
      return {0, Missing};
    }
    const uint16_t raw = static_cast<uint16_t>(echo);
    // Seed with the first sample, including after a lost echo.
    if (previous == Missing) older = last = raw;
    const uint16_t filtered = median(older, last, raw);
    older = last;
    last = raw;
    previous = classify(filtered, previous);
    return {static_cast<uint16_t>((filtered * 10UL + 29) / usPerCm), previous};
  }
};

inline bool elapsed(uint32_t now, uint32_t then, uint32_t interval) {
  return uint32_t(now - then) >= interval;
}
} // namespace desk
