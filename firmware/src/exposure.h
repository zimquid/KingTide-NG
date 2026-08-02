// Photographic exposure math.
//
// Deliberately free of Arduino dependencies so it can be unit tested on a
// host compiler. Everything here is pure -- no I/O, no globals.

#pragma once

#include <stddef.h>

namespace exposure {

// ---------------------------------------------------------------------------
// Illuminance -> EV
// ---------------------------------------------------------------------------
//
// The TSL2591 reports illuminance (lux) arriving at its window, not scene
// luminance. For a cosine-response sensor viewing a uniform luminance L over
// a full hemisphere, E = pi * L.
//
// The reflected-light metering relation is EV100 = log2(L * S / K) with
// S = 100 and the ISO 2720 reflected calibration constant K = 12.5:
//
//     EV100 = log2(L * 8)
//           = log2(8 * E / pi)
//           = log2(E) + log2(8 / pi)
//           = log2(E) + 1.348
//
// Sanity check: full sun on an 18% scene gives L = 0.18 * 100000 / pi
// = 5730 cd/m^2, so E = pi * L = 18000 lux, and EV100 = 14.14 + 1.35 = 15.5.
// Sunny 16 says EV 15. Correct to within the reflectance assumption.
//
// Fitting a baffle narrows the acceptance angle and collects less light, so
// the constant shifts. That is what LUX_TO_EV_DEFAULT is for -- it is a
// starting value to be replaced by a real calibration against a known meter.
constexpr float LUX_TO_EV_DEFAULT = 1.348f;

// Scene EV at ISO 100.
float ev100_from_lux(float lux, float k_cal = LUX_TO_EV_DEFAULT);

// Shift an ISO 100 EV to an arbitrary film speed.
float ev_at_iso(float ev100, float iso);

// ---------------------------------------------------------------------------
// The exposure equation: N^2 / t = 2^EV
// ---------------------------------------------------------------------------

// EV a given aperture/shutter pair is set for.
float ev_from_settings(float aperture, float shutter_seconds);

// Shutter time needed at this aperture, in seconds.
float shutter_for_aperture(float ev, float aperture);

// Aperture needed at this shutter time.
float aperture_for_shutter(float ev, float shutter_seconds);

// ---------------------------------------------------------------------------
// Error
// ---------------------------------------------------------------------------

// Exposure error in stops, following meter convention: positive means
// overexposed (the settings admit more light than the scene needs).
//
// To correct, raise the set EV by this many stops -- stop down, or use a
// faster shutter.
float error_stops(float ev_scene, float ev_set);

}  // namespace exposure
