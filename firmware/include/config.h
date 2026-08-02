// Board wiring and tunables for the XIAO ESP32S3 build.
#pragma once

// --- I2C ------------------------------------------------------------------
// XIAO ESP32S3 default bus: D4 = GPIO5 (SDA), D5 = GPIO6 (SCL).
// The TSL2591 (0x29) and SSD1306 (0x3C) share it. A VEML7700 (0x10) can be
// added later for two-zone metering without touching the wiring.
#define PIN_SDA 5
#define PIN_SCL 6
#define I2C_HZ 400000

#define OLED_ADDR 0x3C
#define OLED_W 128
#define OLED_H 64

// --- Buttons --------------------------------------------------------------
// Wired to GND, using internal pull-ups, so they read LOW when pressed.
#define PIN_BTN_A 1  // D0 -- short: next field, long: calibrate
#define PIN_BTN_B 2  // D1 -- short: increment, long: decrement

#define BTN_DEBOUNCE_MS 25
#define BTN_LONG_PRESS_MS 600
#define BTN_REPEAT_MS 180

// --- Metering -------------------------------------------------------------
#define METER_INTERVAL_MS 250   // 4 Hz, fast enough to feel live
#define METER_SMOOTHING 0.35f   // EMA weight on new readings

// Below this the reading is noise rather than signal.
#define METER_MIN_LUX 0.01f

// --- Display --------------------------------------------------------------
#define UI_FRAME_MS 80
#define BAR_RANGE_STOPS 3.0f    // full-scale deflection either side of centre
#define IN_TOLERANCE_STOPS 0.25f  // inside this, call it correct

// --- Persistence ----------------------------------------------------------
#define NVS_NAMESPACE "kingtide"
