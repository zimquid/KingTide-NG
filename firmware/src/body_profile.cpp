#include "body_profile.h"

#include <math.h>

namespace body {

// Aperture ring, f/1.7 to f/16. Note the first step is only about half a
// stop -- f/1.7 to f/2 is 0.47 EV, not 1.0. Comparing in stops rather than
// raw f-numbers keeps that from skewing the nearest-detent search.
static const Setting QL17_APERTURES[] = {
    {1.7f, "1.7"}, {2.0f, "2"},  {2.8f, "2.8"}, {4.0f, "4"},
    {5.6f, "5.6"}, {8.0f, "8"},  {11.0f, "11"}, {16.0f, "16"},
};

// Shutter ring, 1/4 to 1/500. B is omitted -- it has no metered value.
static const Setting QL17_SHUTTERS[] = {
    {1.0f / 4, "1/4"},     {1.0f / 8, "1/8"},     {1.0f / 15, "1/15"},
    {1.0f / 30, "1/30"},   {1.0f / 60, "1/60"},   {1.0f / 125, "1/125"},
    {1.0f / 250, "1/250"}, {1.0f / 500, "1/500"},
};

const Profile CANONET_QL17_GIII = {
    "Canonet QL17 GIII",
    QL17_APERTURES,
    sizeof(QL17_APERTURES) / sizeof(QL17_APERTURES[0]),
    QL17_SHUTTERS,
    sizeof(QL17_SHUTTERS) / sizeof(QL17_SHUTTERS[0]),
};

// Both scales are compared in log2 space. For apertures the exposure effect
// goes as the square of the f-number, so a stop is 2*log2(N); for shutter
// times it is log2(t) directly. Using the wrong one here would bias the
// nearest-detent search on the unevenly spaced end of the aperture ring.
static float to_stops(float value, bool is_aperture) {
  if (value <= 0.0f) return 0.0f;
  return is_aperture ? 2.0f * log2f(value) : log2f(value);
}

static bool looks_like_aperture(const Setting* settings, size_t count) {
  // Apertures are f-numbers >= 1; shutter entries are fractions of a second.
  return count > 0 && settings[0].value >= 1.0f;
}

size_t nearest_index(const Setting* settings, size_t count, float value) {
  if (count == 0) return 0;
  const bool aperture = looks_like_aperture(settings, count);
  const float target = to_stops(value, aperture);

  size_t best = 0;
  float best_delta = INFINITY;
  for (size_t i = 0; i < count; ++i) {
    const float delta = fabsf(to_stops(settings[i].value, aperture) - target);
    if (delta < best_delta) {
      best_delta = delta;
      best = i;
    }
  }
  return best;
}

int clicks_to(const Setting* settings, size_t count, size_t from_index,
              float target) {
  if (count == 0) return 0;
  const size_t to_index = nearest_index(settings, count, target);
  return static_cast<int>(to_index) - static_cast<int>(from_index);
}

float snap_residual_stops(const Setting* settings, size_t count, float target,
                          bool is_aperture) {
  if (count == 0) return 0.0f;
  const size_t i = nearest_index(settings, count, target);
  return to_stops(settings[i].value, is_aperture) - to_stops(target, is_aperture);
}

}  // namespace body
