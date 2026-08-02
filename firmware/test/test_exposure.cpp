// Host-side checks for the exposure math, against known photographic values.
//
//   g++ -std=c++17 -I../src test_exposure.cpp ../src/exposure.cpp \
//       ../src/body_profile.cpp -o test_exposure && ./test_exposure

#include <cmath>
#include <cstdio>
#include <string>

#include "body_profile.h"
#include "exposure.h"

static int failures = 0;
static int checks = 0;

static void near(const char* what, float got, float want, float tol) {
  ++checks;
  const bool ok = std::fabs(got - want) <= tol;
  if (!ok) ++failures;
  std::printf("  [%s] %-46s got %9.3f  want %9.3f (+/-%.3f)\n",
              ok ? "PASS" : "FAIL", what, got, want, tol);
}

static void eq_int(const char* what, int got, int want) {
  ++checks;
  const bool ok = got == want;
  if (!ok) ++failures;
  std::printf("  [%s] %-46s got %9d  want %9d\n", ok ? "PASS" : "FAIL", what,
              got, want);
}

int main() {
  std::printf("\nSunny 16 and the exposure equation\n");
  // EV 15 is exactly f/16 at 1/128 (256 * 128 = 32768 = 2^15). The nearest
  // real detent, 1/125, lands at 14.97 -- and the sunny-16 rule's 1/ISO
  // shorthand of 1/100 is a further third of a stop down at 14.64.
  near("EV of f/16 at 1/125", exposure::ev_from_settings(16.0f, 1.0f / 125),
       14.966f, 0.02f);
  near("EV of f/16 at 1/100 (sunny-16 shorthand)",
       exposure::ev_from_settings(16.0f, 1.0f / 100), 14.644f, 0.02f);
  // Engraved f-numbers are rounded: the stop below f/16 is really 16/sqrt(2)
  // = 11.314, not the "11" on the ring. Reciprocity across the engraved
  // scale is therefore off by ~0.08 stops, which is a property of the ring
  // rather than an error in the math.
  near("engraved f/11 @ 1/250 vs f/16 @ 1/125",
       exposure::ev_from_settings(11.0f, 1.0f / 250) -
           exposure::ev_from_settings(16.0f, 1.0f / 125),
       -0.081f, 0.005f);
  near("true f/11.314 @ 1/250 == f/16 @ 1/125",
       exposure::ev_from_settings(11.3137f, 1.0f / 250) -
           exposure::ev_from_settings(16.0f, 1.0f / 125),
       0.0f, 0.002f);
  // Opening one stop halves the required time.
  near("f/8 @ EV15 shutter", exposure::shutter_for_aperture(15.0f, 8.0f),
       1.0f / 512, 1e-5f);
  near("1/500 @ EV15 aperture",
       exposure::aperture_for_shutter(15.0f, 1.0f / 500), 8.09f, 0.02f);

  std::printf("\nIlluminance -> EV\n");
  // Full sun, 18%% scene: L = 0.18 * 100000 / pi = 5730 cd/m^2,
  // so a hemispherical sensor sees E = pi * L = 18000 lux, giving EV ~15.5.
  near("18000 lux -> EV100", exposure::ev100_from_lux(18000.0f), 15.49f, 0.05f);
  // Each doubling of illuminance is one stop.
  near("doubling lux is one stop",
       exposure::ev100_from_lux(2000.0f) - exposure::ev100_from_lux(1000.0f),
       1.0f, 1e-4f);
  // Typical interior, ~150 lux at the sensor, lands around EV 8.5.
  near("150 lux -> EV100", exposure::ev100_from_lux(150.0f), 8.58f, 0.05f);

  std::printf("\nFilm speed\n");
  near("ISO 400 is 2 stops over ISO 100",
       exposure::ev_at_iso(12.0f, 400.0f) - exposure::ev_at_iso(12.0f, 100.0f),
       2.0f, 1e-4f);
  near("ISO 50 is 1 stop under ISO 100", exposure::ev_at_iso(12.0f, 50.0f),
       11.0f, 1e-4f);

  std::printf("\nError sign convention (positive = overexposed)\n");
  {
    // Scene needs EV 15; camera set to EV 13 admits 2 stops too much light.
    const float ev_set = exposure::ev_from_settings(8.0f, 1.0f / 125);
    near("set EV of f/8 @ 1/125", ev_set, 12.97f, 0.05f);
    near("2 stops over reads +2", exposure::error_stops(15.0f, 13.0f), 2.0f,
         1e-4f);
    near("2 stops under reads -2", exposure::error_stops(11.0f, 13.0f), -2.0f,
         1e-4f);
  }

  std::printf("\nQL17 ring snapping\n");
  {
    const auto& p = body::CANONET_QL17_GIII;
    eq_int("aperture count", static_cast<int>(p.aperture_count), 8);
    eq_int("shutter count", static_cast<int>(p.shutter_count), 8);

    // f/6.3 sits between f/5.6 and f/8; in stops it is nearer f/5.6.
    const size_t i =
        body::nearest_index(p.apertures, p.aperture_count, 6.3f);
    eq_int("f/6.3 snaps to f/5.6 (index 4)", static_cast<int>(i), 4);

    // From f/2.8 (index 2) to f/8 (index 5) is three clicks towards stopped
    // down.
    eq_int("f/2.8 -> f/8 is +3 clicks",
           body::clicks_to(p.apertures, p.aperture_count, 2, 8.0f), 3);
    eq_int("f/11 -> f/4 is -3 clicks",
           body::clicks_to(p.apertures, p.aperture_count, 6, 4.0f), -3);

    // 1/200 s snaps to 1/250 (index 6), one click faster than 1/125.
    eq_int("1/200 snaps to 1/250 (index 6)",
           static_cast<int>(body::nearest_index(p.shutters, p.shutter_count,
                                                1.0f / 200)),
           6);

    // The half-stop gap at the fast end of the aperture ring: f/1.7 -> f/2 is
    // 0.47 stops, not a full one. Comparing raw f-numbers would get this
    // wrong.
    near("f/1.7 to f/2 gap in stops",
         2.0f * std::log2(2.0f) - 2.0f * std::log2(1.7f), 0.469f, 0.005f);

    // Snapping residual: f/6.3 lands on f/5.6, 0.34 stops open.
    near("f/6.3 snap residual",
         body::snap_residual_stops(p.apertures, p.aperture_count, 6.3f, true),
         -0.340f, 0.01f);
  }

  std::printf("\nEnd-to-end: bright overcast, ISO 400, shutter priority\n");
  {
    const auto& p = body::CANONET_QL17_GIII;
    const float lux = 4000.0f;
    const float ev100 = exposure::ev100_from_lux(lux);
    const float ev400 = exposure::ev_at_iso(ev100, 400.0f);
    near("EV100 at 4000 lux", ev100, 13.31f, 0.05f);
    near("EV at ISO 400", ev400, 15.31f, 0.05f);

    // Hold 1/125, solve for aperture. f/18 is past the end of the QL17's
    // ring, so it snaps to f/16 and leaves a residual the UI should show.
    const float want_n = exposure::aperture_for_shutter(ev400, 1.0f / 125);
    near("aperture at 1/125", want_n, 18.05f, 0.05f);
    eq_int("snaps to f/16 (index 7)",
           static_cast<int>(
               body::nearest_index(p.apertures, p.aperture_count, want_n)),
           7);
    // Sitting at f/4 (index 3), the ring needs four clicks right.
    eq_int("from f/4 that is +4 clicks",
           body::clicks_to(p.apertures, p.aperture_count, 3, want_n), 4);
    near("residual after snapping to f/16",
         body::snap_residual_stops(p.apertures, p.aperture_count, want_n, true),
         -0.340f, 0.02f);
    // A faster shutter brings it back onto the ring properly.
    near("aperture at 1/500",
         exposure::aperture_for_shutter(ev400, 1.0f / 500), 9.03f, 0.05f);
  }

  std::printf("\n%d checks, %d failures\n\n", checks, failures);
  return failures == 0 ? 0 : 1;
}
