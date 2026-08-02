// Hot-shoe light meter -- build 1.
//
// Metering and closed-loop guidance with manually entered aperture and
// shutter. The ring camera replaces the manual entry later; everything else
// here stays as it is, which is why this is worth having working first.
//
// Controls:
//   A short  next field           A long   calibration screen
//   B short  increment field      B long   decrement, then auto-repeats

#include <Arduino.h>
#include <Wire.h>
#include <math.h>

#include "body_profile.h"
#include "buttons.h"
#include "config.h"
#include "exposure.h"
#include "meter.h"
#include "settings.h"
#include "ui.h"

namespace {

enum class Screen : uint8_t { Guide, Calibrate };

settings::State cfg;
const body::Profile& profile = body::CANONET_QL17_GIII;

Screen screen = Screen::Guide;
ui::Field selected = ui::Field::Iso;

meter::Reading last;
float ev100_smoothed = NAN;

uint32_t next_meter_at = 0;
uint32_t next_frame_at = 0;
bool settings_dirty = false;
uint32_t settings_dirty_at = 0;

// Calibration screen state.
float cal_ev_known = 15.0f;

// --- helpers --------------------------------------------------------------

size_t iso_index() { return settings::nearest_iso_index(cfg.iso); }

void step_field(int delta) {
  switch (selected) {
    case ui::Field::Iso: {
      int i = static_cast<int>(iso_index()) + delta;
      if (i < 0) i = static_cast<int>(settings::ISO_STEP_COUNT) - 1;
      if (i >= static_cast<int>(settings::ISO_STEP_COUNT)) i = 0;
      cfg.iso = settings::ISO_STEPS[i];
      break;
    }
    case ui::Field::Aperture: {
      int i = static_cast<int>(cfg.aperture_index) + delta;
      if (i < 0) i = static_cast<int>(profile.aperture_count) - 1;
      if (i >= static_cast<int>(profile.aperture_count)) i = 0;
      cfg.aperture_index = static_cast<size_t>(i);
      break;
    }
    case ui::Field::Shutter: {
      int i = static_cast<int>(cfg.shutter_index) + delta;
      if (i < 0) i = static_cast<int>(profile.shutter_count) - 1;
      if (i >= static_cast<int>(profile.shutter_count)) i = 0;
      cfg.shutter_index = static_cast<size_t>(i);
      break;
    }
    case ui::Field::Priority:
      cfg.priority = (cfg.priority == settings::Priority::Aperture)
                         ? settings::Priority::Shutter
                         : settings::Priority::Aperture;
      break;
  }
  settings_dirty = true;
  settings_dirty_at = millis();
}

// Build everything the display needs from the current settings and reading.
ui::View build_view() {
  ui::View v;
  const body::Setting& ap = profile.apertures[cfg.aperture_index];
  const body::Setting& sh = profile.shutters[cfg.shutter_index];

  v.iso = cfg.iso;
  v.aperture_label = ap.label;
  v.shutter_label = sh.label;
  v.aperture_priority = (cfg.priority == settings::Priority::Aperture);
  v.selected = selected;
  v.saturated = last.saturated;
  v.underrange = last.underrange;
  v.meter_valid = last.valid && !isnan(ev100_smoothed);

  if (!v.meter_valid) return v;

  v.ev100 = ev100_smoothed;
  v.ev_at_iso = exposure::ev_at_iso(ev100_smoothed, cfg.iso);

  const float ev_set = exposure::ev_from_settings(ap.value, sh.value);
  v.error_stops = exposure::error_stops(v.ev_at_iso, ev_set);

  // Solve for whichever ring the priority mode says is free, then express the
  // answer as detents on that ring.
  if (v.aperture_priority) {
    // Aperture held; shutter is free.
    const float want = exposure::shutter_for_aperture(v.ev_at_iso, ap.value);
    v.clicks = body::clicks_to(profile.shutters, profile.shutter_count,
                               cfg.shutter_index, want);
    const size_t idx = body::nearest_index(profile.shutters,
                                           profile.shutter_count, want);
    v.target_label = profile.shutters[idx].label;
    v.residual_stops = body::snap_residual_stops(
        profile.shutters, profile.shutter_count, want, /*is_aperture=*/false);
    v.off_scale = want > profile.shutters[0].value ||
                  want < profile.shutters[profile.shutter_count - 1].value;
  } else {
    // Shutter held; aperture is free.
    const float want = exposure::aperture_for_shutter(v.ev_at_iso, sh.value);
    v.clicks = body::clicks_to(profile.apertures, profile.aperture_count,
                               cfg.aperture_index, want);
    const size_t idx = body::nearest_index(profile.apertures,
                                           profile.aperture_count, want);
    v.target_label = profile.apertures[idx].label;
    v.residual_stops = body::snap_residual_stops(
        profile.apertures, profile.aperture_count, want, /*is_aperture=*/true);
    v.off_scale = want < profile.apertures[0].value ||
                  want > profile.apertures[profile.aperture_count - 1].value;
  }
  return v;
}

void handle_guide(buttons::Event e) {
  switch (e) {
    case buttons::Event::AShort:
      selected = static_cast<ui::Field>(
          (static_cast<uint8_t>(selected) + 1) % ui::FIELD_COUNT);
      break;
    case buttons::Event::ALong:
      screen = Screen::Calibrate;
      // Seed from the current reading so the user nudges rather than dials in
      // from nothing.
      if (!isnan(ev100_smoothed)) cal_ev_known = roundf(ev100_smoothed * 10) / 10;
      break;
    case buttons::Event::BShort:
      step_field(+1);
      break;
    case buttons::Event::BLong:
    case buttons::Event::BRepeat:
      step_field(-1);
      break;
    default:
      break;
  }
}

void handle_calibrate(buttons::Event e) {
  switch (e) {
    case buttons::Event::BShort:
      cal_ev_known += 0.1f;
      break;
    case buttons::Event::BLong:
    case buttons::Event::BRepeat:
      cal_ev_known -= 0.1f;
      break;
    case buttons::Event::AShort:
    case buttons::Event::ALong:
      if (last.lux > 0.0f) {
        cfg.k_cal = meter::solve_calibration(last.lux, cal_ev_known);
        settings::save(cfg);
        settings_dirty = false;
      }
      screen = Screen::Guide;
      break;
    default:
      break;
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(I2C_HZ);

  buttons::begin();
  settings::load(cfg);

  if (!ui::begin()) {
    // Nothing to show it on, so the serial log is the only channel left.
    Serial.println("SSD1306 not found at 0x3C");
    while (true) delay(1000);
  }

  if (!meter::begin()) {
    ui::draw_message("TSL2591 not found", "check I2C wiring");
    while (true) delay(1000);
  }

  ui::draw_message("KingTide", profile.name);
  delay(900);
  meter::start();
}

void loop() {
  const uint32_t now = millis();

  const buttons::Event e = buttons::poll();
  if (e != buttons::Event::None) {
    if (screen == Screen::Guide) {
      handle_guide(e);
    } else {
      handle_calibrate(e);
    }
  }

  // Metering runs free; poll() returns true only when a reading completes.
  meter::Reading r;
  if (meter::poll(cfg.k_cal, r)) {
    last = r;
    if (r.valid) {
      ev100_smoothed = isnan(ev100_smoothed)
                           ? r.ev100
                           : ev100_smoothed + METER_SMOOTHING *
                                                  (r.ev100 - ev100_smoothed);
    }
    next_meter_at = now + METER_INTERVAL_MS;
  }
  if (!meter::busy() && static_cast<int32_t>(now - next_meter_at) >= 0) {
    meter::start();
  }

  if (static_cast<int32_t>(now - next_frame_at) >= 0) {
    next_frame_at = now + UI_FRAME_MS;
    if (screen == Screen::Guide) {
      ui::draw_guide(build_view());
    } else {
      ui::draw_calibration(last.lux, cal_ev_known,
                           meter::solve_calibration(last.lux, cal_ev_known));
    }
  }

  // Coalesce NVS writes -- the flash has a finite erase budget and holding a
  // button would otherwise write on every repeat.
  if (settings_dirty && now - settings_dirty_at > 3000) {
    settings::save(cfg);
    settings_dirty = false;
  }
}
