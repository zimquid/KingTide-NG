// TSL2591 light meter with auto-ranging.
//
// The sensor's usable range only reaches the ~19 stops claimed for it if gain
// and integration time are driven across their full ladder. Left on one
// setting it saturates in daylight and reads noise indoors, so auto-ranging
// is what makes this a meter rather than a lux toy.
//
// Non-blocking by design. An integration period is 100-600 ms, and auto-
// ranging may need several of them; stalling the main loop for that long
// would make the guidance display feel broken exactly when it matters, while
// the user is turning a ring and watching the needle.

#pragma once

#include <Adafruit_TSL2591.h>
#include <stdint.h>

namespace meter {

struct Reading {
  float lux = 0.0f;
  float ev100 = 0.0f;
  bool valid = false;
  bool saturated = false;   // too bright even at minimum sensitivity
  bool underrange = false;  // too dark even at maximum sensitivity
  uint8_t rung = 0;         // position on the sensitivity ladder
  uint16_t ch0 = 0;         // raw full-spectrum count, for diagnostics
};

// Brings up the sensor. Returns false if it is not on the bus.
bool begin();

// Kick off a measurement. Cheap; returns immediately.
void start();

// Call every loop. Returns true exactly once per measurement, when `out` has
// been filled. Handles re-ranging internally across several integrations.
bool poll(float k_cal, Reading& out);

// True while a measurement is in flight.
bool busy();

uint8_t ladder_size();
const char* rung_name(uint8_t rung);

// Solve the calibration constant from a reading of known EV.
//   k_cal = ev_known - log2(lux)
float solve_calibration(float lux, float ev100_known);

}  // namespace meter
