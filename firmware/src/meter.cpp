#include "meter.h"

#include <Arduino.h>
#include <math.h>

#include "config.h"
#include "exposure.h"

namespace meter {
namespace {

Adafruit_TSL2591 tsl(2591);
bool ready = false;

struct Rung {
  tsl2591Gain_t gain;
  tsl2591IntegrationTime_t integration;
  const char* name;
  uint16_t full_scale;  // ADC ceiling for this integration time
  uint16_t ms;
};

// Ordered least to most sensitive. Gain dominates, so the ladder walks gain
// first and uses integration time to fill the gaps between gain steps.
const Rung LADDER[] = {
    {TSL2591_GAIN_LOW, TSL2591_INTEGRATIONTIME_100MS, "1x/100ms", 36863, 100},
    {TSL2591_GAIN_LOW, TSL2591_INTEGRATIONTIME_200MS, "1x/200ms", 65535, 200},
    {TSL2591_GAIN_LOW, TSL2591_INTEGRATIONTIME_400MS, "1x/400ms", 65535, 400},
    {TSL2591_GAIN_MED, TSL2591_INTEGRATIONTIME_100MS, "25x/100ms", 36863, 100},
    {TSL2591_GAIN_MED, TSL2591_INTEGRATIONTIME_200MS, "25x/200ms", 65535, 200},
    {TSL2591_GAIN_MED, TSL2591_INTEGRATIONTIME_400MS, "25x/400ms", 65535, 400},
    {TSL2591_GAIN_HIGH, TSL2591_INTEGRATIONTIME_100MS, "428x/100ms", 36863, 100},
    {TSL2591_GAIN_HIGH, TSL2591_INTEGRATIONTIME_200MS, "428x/200ms", 65535, 200},
    {TSL2591_GAIN_HIGH, TSL2591_INTEGRATIONTIME_400MS, "428x/400ms", 65535, 400},
    {TSL2591_GAIN_MAX, TSL2591_INTEGRATIONTIME_200MS, "9876x/200ms", 65535, 200},
    {TSL2591_GAIN_MAX, TSL2591_INTEGRATIONTIME_400MS, "9876x/400ms", 65535, 400},
    {TSL2591_GAIN_MAX, TSL2591_INTEGRATIONTIME_600MS, "9876x/600ms", 65535, 600},
};
constexpr uint8_t LADDER_N = sizeof(LADDER) / sizeof(LADDER[0]);

// Stay clear of the ADC ceiling -- the lux conversion goes non-linear well
// before the raw count actually clips.
constexpr float SAT_FRACTION = 0.85f;
// Below this fraction of full scale, step up for a better signal-to-noise
// ratio. Far enough from SAT_FRACTION that the two cannot chatter.
constexpr float LOW_FRACTION = 0.02f;

// Re-ranging costs one integration period each, so cap it. From the previous
// reading it normally settles in one step.
constexpr uint8_t MAX_ATTEMPTS = 5;

uint8_t current_rung = 5;  // mid-ladder start
uint8_t attempts = 0;
uint32_t deadline = 0;
bool integrating = false;

void apply(uint8_t rung) {
  current_rung = rung;
  tsl.setGain(LADDER[rung].gain);
  tsl.setTiming(LADDER[rung].integration);
  // A settings change restarts the ADC cycle, so the next window is only
  // valid a full integration period from now. The margin covers I2C overhead.
  deadline = millis() + LADDER[rung].ms + 30;
}

}  // namespace

bool begin() {
  ready = tsl.begin();
  if (ready) apply(current_rung);
  return ready;
}

bool busy() { return integrating; }

void start() {
  if (!ready || integrating) return;
  integrating = true;
  attempts = 0;
  apply(current_rung);
}

bool poll(float k_cal, Reading& out) {
  if (!ready) {
    out = Reading{};
    return false;
  }
  if (!integrating || static_cast<int32_t>(millis() - deadline) < 0) {
    return false;
  }

  const uint32_t raw = tsl.getFullLuminosity();
  const uint16_t ch0 = raw & 0xFFFF;
  const uint16_t ch1 = raw >> 16;

  const float scale = static_cast<float>(LADDER[current_rung].full_scale);
  const float frac = ch0 / scale;

  // Re-range and wait another integration period, unless we are out of
  // attempts or already at the end of the ladder.
  if (++attempts < MAX_ATTEMPTS) {
    if (frac > SAT_FRACTION && current_rung > 0) {
      apply(current_rung - 1);
      return false;
    }
    if (frac < LOW_FRACTION && current_rung < LADDER_N - 1) {
      apply(current_rung + 1);
      return false;
    }
  }

  integrating = false;

  Reading r;
  r.ch0 = ch0;
  r.rung = current_rung;
  r.saturated = (frac > SAT_FRACTION && current_rung == 0);
  r.underrange = (frac < LOW_FRACTION && current_rung == LADDER_N - 1);

  r.lux = tsl.calculateLux(ch0, ch1);
  if (isnan(r.lux) || isinf(r.lux) || r.lux < METER_MIN_LUX) {
    r.lux = METER_MIN_LUX;
    r.underrange = true;
  }

  r.ev100 = exposure::ev100_from_lux(r.lux, k_cal);
  r.valid = !r.saturated && !r.underrange;
  out = r;
  return true;
}

uint8_t ladder_size() { return LADDER_N; }

const char* rung_name(uint8_t rung) {
  return rung < LADDER_N ? LADDER[rung].name : "?";
}

float solve_calibration(float lux, float ev100_known) {
  if (lux <= 0.0f) return exposure::LUX_TO_EV_DEFAULT;
  return ev100_known - log2f(lux);
}

}  // namespace meter
