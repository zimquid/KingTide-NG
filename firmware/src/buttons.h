// Two-button input with debounce, long-press and auto-repeat.
#pragma once

#include <stdint.h>

namespace buttons {

enum class Event : uint8_t {
  None,
  AShort,
  ALong,
  BShort,
  BLong,
  BRepeat,  // held, firing repeatedly -- for scrolling ISO quickly
};

void begin();

// Call every loop. Returns at most one event per call.
Event poll();

}  // namespace buttons
