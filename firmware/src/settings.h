// Persistent state, held in NVS so a flat battery does not lose calibration.
#pragma once

#include <stddef.h>

namespace settings {

// Which ring the user holds fixed; the meter solves for the other.
enum class Priority : uint8_t { Aperture = 0, Shutter = 1 };

struct State {
  float iso = 400.0f;
  float k_cal = 0.0f;          // lux -> EV constant; 0 means "use default"
  size_t aperture_index = 4;   // f/5.6 on the QL17 ring
  size_t shutter_index = 5;    // 1/125
  Priority priority = Priority::Aperture;
};

void load(State& s);
void save(const State& s);

// Film speeds worth having on a dial. Standard ISO series.
extern const float ISO_STEPS[];
extern const size_t ISO_STEP_COUNT;

size_t nearest_iso_index(float iso);

}  // namespace settings
