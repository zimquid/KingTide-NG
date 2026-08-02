#include "buttons.h"

#include <Arduino.h>

#include "config.h"

namespace buttons {
namespace {

struct Button {
  uint8_t pin;
  bool stable_down = false;
  bool raw_down = false;
  uint32_t last_change = 0;
  uint32_t pressed_at = 0;
  bool long_fired = false;
  uint32_t last_repeat = 0;
};

Button a{PIN_BTN_A};
Button b{PIN_BTN_B};

// Debounce, then report edges. Long-press fires while still held, so the
// button does not have to be released for the action to happen.
void update(Button& btn, uint32_t now) {
  const bool down = digitalRead(btn.pin) == LOW;
  if (down != btn.raw_down) {
    btn.raw_down = down;
    btn.last_change = now;
  }
  if (now - btn.last_change < BTN_DEBOUNCE_MS) return;

  if (down != btn.stable_down) {
    btn.stable_down = down;
    if (down) {
      btn.pressed_at = now;
      btn.long_fired = false;
      btn.last_repeat = now;
    }
  }
}

}  // namespace

void begin() {
  pinMode(PIN_BTN_A, INPUT_PULLUP);
  pinMode(PIN_BTN_B, INPUT_PULLUP);
}

Event poll() {
  const uint32_t now = millis();
  const bool was_a = a.stable_down;
  const bool was_b = b.stable_down;

  update(a, now);
  update(b, now);

  // Long presses fire on the way down, once.
  if (a.stable_down && !a.long_fired &&
      now - a.pressed_at >= BTN_LONG_PRESS_MS) {
    a.long_fired = true;
    return Event::ALong;
  }
  if (b.stable_down && !b.long_fired &&
      now - b.pressed_at >= BTN_LONG_PRESS_MS) {
    b.long_fired = true;
    return Event::BLong;
  }

  // B auto-repeats once past the long-press point, so ISO scrolls.
  if (b.stable_down && b.long_fired && now - b.last_repeat >= BTN_REPEAT_MS) {
    b.last_repeat = now;
    return Event::BRepeat;
  }

  // Short presses fire on release, and only if the long press did not.
  if (was_a && !a.stable_down && !a.long_fired) return Event::AShort;
  if (was_b && !b.stable_down && !b.long_fired) return Event::BShort;

  return Event::None;
}

}  // namespace buttons
