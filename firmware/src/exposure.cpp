#include "exposure.h"

#include <math.h>

namespace exposure {

float ev100_from_lux(float lux, float k_cal) {
  if (lux <= 0.0f) return -INFINITY;
  return log2f(lux) + k_cal;
}

float ev_at_iso(float ev100, float iso) {
  if (iso <= 0.0f) return ev100;
  return ev100 + log2f(iso / 100.0f);
}

float ev_from_settings(float aperture, float shutter_seconds) {
  if (aperture <= 0.0f || shutter_seconds <= 0.0f) return NAN;
  return log2f((aperture * aperture) / shutter_seconds);
}

float shutter_for_aperture(float ev, float aperture) {
  return (aperture * aperture) / powf(2.0f, ev);
}

float aperture_for_shutter(float ev, float shutter_seconds) {
  return sqrtf(shutter_seconds * powf(2.0f, ev));
}

float error_stops(float ev_scene, float ev_set) {
  return ev_scene - ev_set;
}

}  // namespace exposure
