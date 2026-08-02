// A camera body's available shutter speeds and apertures.
//
// This is what makes the guidance concrete: the meter does not say "you need
// f/6.3", it says "turn the aperture ring one click right", because it knows
// which detents the ring actually has.
//
// Host-testable -- no Arduino dependencies.

#pragma once

#include <stddef.h>

namespace body {

struct Setting {
  float value;         // aperture f-number, or shutter time in seconds
  const char* label;   // as engraved on the ring
};

struct Profile {
  const char* name;
  const Setting* apertures;
  size_t aperture_count;
  const Setting* shutters;
  size_t shutter_count;
};

// Canon Canonet QL17 GIII: fixed 40 mm f/1.7, Copal leaf shutter.
// Aperture ring also carries an 'A' position for shutter priority, which is
// not represented here -- in 'A' the camera picks the aperture internally and
// there is nothing on the ring to read.
extern const Profile CANONET_QL17_GIII;

// Index of the detent closest to `value`, compared in stops so the spacing of
// the scale is respected rather than its raw numbers. Returns 0 on an empty
// set.
size_t nearest_index(const Setting* settings, size_t count, float value);

// Signed detent distance from `from_index` to the detent nearest `target`.
// Positive means move towards the end of the array -- towards smaller
// apertures, or faster shutter speeds. This is the click count to display.
int clicks_to(const Setting* settings, size_t count, size_t from_index,
              float target);

// Residual error in stops after snapping `target` to the nearest detent.
// Non-zero because real rings are quantised; worth showing so the user knows
// whether they are 1/6 of a stop out or 1/2.
float snap_residual_stops(const Setting* settings, size_t count, float target,
                          bool is_aperture);

}  // namespace body
