// SSD1306 rendering.
//
// The main screen is a needle, not a number. When adjusting a ring you want
// to know which way and how far, not to read a float and do arithmetic.

#pragma once

#include <stdint.h>

namespace ui {

enum class Field : uint8_t { Iso = 0, Aperture = 1, Shutter = 2, Priority = 3 };
constexpr uint8_t FIELD_COUNT = 4;

struct View {
  // Scene
  float ev100 = 0.0f;
  float ev_at_iso = 0.0f;
  bool meter_valid = false;
  bool saturated = false;
  bool underrange = false;

  // Current settings
  float iso = 400.0f;
  const char* aperture_label = "5.6";
  const char* shutter_label = "1/125";
  bool aperture_priority = true;

  // Guidance
  float error_stops = 0.0f;   // + = overexposed
  int clicks = 0;             // on the ring being solved for
  const char* target_label = "";
  float residual_stops = 0.0f;  // left over after snapping to a detent
  bool off_scale = false;       // correct exposure is past the ring's end

  Field selected = Field::Iso;
};

bool begin();

void draw_guide(const View& v);
void draw_calibration(float lux, float ev_known, float k_preview);
void draw_message(const char* line1, const char* line2);

}  // namespace ui
