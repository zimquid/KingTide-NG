#include "ui.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include <stdio.h>

#include "config.h"

namespace ui {
namespace {

Adafruit_SSD1306 oled(OLED_W, OLED_H, &Wire, -1);

// Vertical layout. 64 rows is tight, so these are fixed rather than computed.
constexpr int16_t Y_HEADER = 0;
constexpr int16_t Y_READOUT = 10;
constexpr int16_t Y_BAR = 29;
constexpr int16_t Y_GUIDE = 45;
constexpr int16_t Y_FOOTER = 56;

constexpr int16_t BAR_AXIS = Y_BAR + 6;
constexpr int16_t BAR_LEFT = 4;
constexpr int16_t BAR_RIGHT = OLED_W - 5;
constexpr int16_t BAR_CENTRE = OLED_W / 2;

void underline(int16_t x, int16_t y, uint8_t chars, uint8_t size) {
  oled.drawFastHLine(x, y + 8 * size, 6 * size * chars - 1, SSD1306_WHITE);
}

void draw_bar(float error_stops, bool valid) {
  const float px_per_stop = (BAR_RIGHT - BAR_CENTRE) / BAR_RANGE_STOPS;

  oled.drawFastHLine(BAR_LEFT, BAR_AXIS, BAR_RIGHT - BAR_LEFT, SSD1306_WHITE);

  // Stop ticks either side of centre.
  for (int s = -3; s <= 3; ++s) {
    const int16_t x = BAR_CENTRE + static_cast<int16_t>(s * px_per_stop);
    if (x < BAR_LEFT || x > BAR_RIGHT) continue;
    const int16_t h = (s == 0) ? 6 : 3;
    oled.drawFastVLine(x, BAR_AXIS - h, h, SSD1306_WHITE);
  }

  if (!valid) return;

  // Clamp the marker but flag that it is pinned, so a wildly wrong setting
  // does not look like a small one.
  const bool pinned = fabsf(error_stops) > BAR_RANGE_STOPS;
  const float clamped = pinned ? copysignf(BAR_RANGE_STOPS, error_stops)
                               : error_stops;
  const int16_t mx = BAR_CENTRE + static_cast<int16_t>(clamped * px_per_stop);

  if (fabsf(error_stops) <= IN_TOLERANCE_STOPS) {
    // In tolerance: a solid block reads as "stop adjusting" at a glance.
    oled.fillRect(BAR_CENTRE - 5, BAR_AXIS + 2, 11, 6, SSD1306_WHITE);
  } else {
    oled.fillTriangle(mx, BAR_AXIS + 1, mx - 4, BAR_AXIS + 8, mx + 4,
                      BAR_AXIS + 8, SSD1306_WHITE);
  }
  if (pinned) {
    const int16_t tip = (error_stops > 0) ? BAR_RIGHT : BAR_LEFT;
    oled.fillTriangle(tip, BAR_AXIS + 4, tip - (error_stops > 0 ? 5 : -5),
                      BAR_AXIS + 1, tip - (error_stops > 0 ? 5 : -5),
                      BAR_AXIS + 7, SSD1306_WHITE);
  }
}

}  // namespace

bool begin() {
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) return false;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.display();
  return true;
}

void draw_guide(const View& v) {
  char buf[32];
  oled.clearDisplay();

  // --- header: ISO left, scene EV right ---
  oled.setTextSize(1);
  oled.setCursor(0, Y_HEADER);
  snprintf(buf, sizeof(buf), "ISO %d", static_cast<int>(lroundf(v.iso)));
  oled.print(buf);
  if (v.selected == Field::Iso) {
    underline(0, Y_HEADER, strlen(buf), 1);
  }

  if (v.meter_valid) {
    snprintf(buf, sizeof(buf), "EV%4.1f", static_cast<double>(v.ev100));
  } else {
    snprintf(buf, sizeof(buf), "EV --");
  }
  oled.setCursor(OLED_W - 6 * strlen(buf), Y_HEADER);
  oled.print(buf);

  // --- readout: shutter and aperture at size 2 ---
  oled.setTextSize(2);
  oled.setCursor(0, Y_READOUT);
  oled.print(v.shutter_label);
  if (v.selected == Field::Shutter) {
    underline(0, Y_READOUT, strlen(v.shutter_label), 2);
  }

  snprintf(buf, sizeof(buf), "f%s", v.aperture_label);
  const int16_t ax = OLED_W - 12 * strlen(buf);
  oled.setCursor(ax, Y_READOUT);
  oled.print(buf);
  if (v.selected == Field::Aperture) {
    underline(ax, Y_READOUT, strlen(buf), 2);
  }

  // --- error bar ---
  draw_bar(v.error_stops, v.meter_valid);

  // --- guidance line ---
  oled.setTextSize(1);
  oled.setCursor(0, Y_GUIDE);
  if (!v.meter_valid) {
    oled.print(v.saturated ? "TOO BRIGHT" : "TOO DARK");
  } else if (v.off_scale) {
    snprintf(buf, sizeof(buf), "past f%s - change ring", v.target_label);
    oled.print(buf);
  } else if (v.clicks == 0) {
    snprintf(buf, sizeof(buf), "OK  %+.1f EV",
             static_cast<double>(v.error_stops));
    oled.print(buf);
  } else {
    const char* ring = v.aperture_priority ? "shutter" : "f";
    snprintf(buf, sizeof(buf), "%s %d click%s %s", ring, abs(v.clicks),
             abs(v.clicks) == 1 ? "" : "s", v.clicks > 0 ? "\x1a" : "\x1b");
    oled.print(buf);
  }

  // --- footer: priority mode and snapping residual ---
  oled.setCursor(0, Y_FOOTER);
  snprintf(buf, sizeof(buf), "%s", v.aperture_priority ? "Av" : "Tv");
  oled.print(buf);
  if (v.selected == Field::Priority) {
    underline(0, Y_FOOTER, strlen(buf), 1);
  }

  if (v.meter_valid && fabsf(v.residual_stops) >= 0.05f) {
    snprintf(buf, sizeof(buf), "snap %+.2f", static_cast<double>(v.residual_stops));
    oled.setCursor(OLED_W - 6 * strlen(buf), Y_FOOTER);
    oled.print(buf);
  }

  oled.display();
}

void draw_calibration(float lux, float ev_known, float k_preview) {
  char buf[32];
  oled.clearDisplay();
  oled.setTextSize(1);

  oled.setCursor(0, 0);
  oled.print("CALIBRATE");
  oled.drawFastHLine(0, 9, OLED_W, SSD1306_WHITE);

  oled.setCursor(0, 14);
  snprintf(buf, sizeof(buf), "measured %.1f lux", static_cast<double>(lux));
  oled.print(buf);

  oled.setTextSize(2);
  oled.setCursor(0, 26);
  snprintf(buf, sizeof(buf), "EV %.1f", static_cast<double>(ev_known));
  oled.print(buf);

  oled.setTextSize(1);
  oled.setCursor(0, 45);
  snprintf(buf, sizeof(buf), "k = %+.3f", static_cast<double>(k_preview));
  oled.print(buf);

  oled.setCursor(0, Y_FOOTER);
  oled.print("B:+  hold B:-  A:save");
  oled.display();
}

void draw_message(const char* line1, const char* line2) {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 24);
  oled.print(line1);
  if (line2) {
    oled.setCursor(0, 36);
    oled.print(line2);
  }
  oled.display();
}

}  // namespace ui
