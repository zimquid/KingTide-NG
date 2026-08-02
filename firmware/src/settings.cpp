#include "settings.h"

#include <Preferences.h>
#include <math.h>

#include "config.h"
#include "exposure.h"

namespace settings {

const float ISO_STEPS[] = {25.0f,  50.0f,  64.0f,   100.0f, 125.0f, 160.0f,
                           200.0f, 400.0f, 800.0f,  1600.0f, 3200.0f};
const size_t ISO_STEP_COUNT = sizeof(ISO_STEPS) / sizeof(ISO_STEPS[0]);

size_t nearest_iso_index(float iso) {
  size_t best = 0;
  float best_delta = INFINITY;
  for (size_t i = 0; i < ISO_STEP_COUNT; ++i) {
    const float delta = fabsf(log2f(ISO_STEPS[i]) - log2f(iso));
    if (delta < best_delta) {
      best_delta = delta;
      best = i;
    }
  }
  return best;
}

void load(State& s) {
  Preferences p;
  if (!p.begin(NVS_NAMESPACE, /*readOnly=*/true)) {
    s.k_cal = exposure::LUX_TO_EV_DEFAULT;
    return;
  }
  s.iso = p.getFloat("iso", 400.0f);
  s.k_cal = p.getFloat("kcal", exposure::LUX_TO_EV_DEFAULT);
  s.aperture_index = p.getUChar("ap", 4);
  s.shutter_index = p.getUChar("sh", 5);
  s.priority = static_cast<Priority>(p.getUChar("prio", 0));
  p.end();

  // A zeroed or wildly out-of-range constant means the NVS entry is stale or
  // was never written; fall back rather than metering nonsense.
  if (!isfinite(s.k_cal) || fabsf(s.k_cal) > 20.0f) {
    s.k_cal = exposure::LUX_TO_EV_DEFAULT;
  }
}

void save(const State& s) {
  Preferences p;
  if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return;
  p.putFloat("iso", s.iso);
  p.putFloat("kcal", s.k_cal);
  p.putUChar("ap", static_cast<uint8_t>(s.aperture_index));
  p.putUChar("sh", static_cast<uint8_t>(s.shutter_index));
  p.putUChar("prio", static_cast<uint8_t>(s.priority));
  p.end();
}

}  // namespace settings
