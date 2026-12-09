#include "wired.h"

#include <Arduino.h>

#include "config.h"

namespace wired {

namespace {

struct Taste {
  int pin;
  char side;
  buttons::Kind kind;
  bool enabled;
  int stable;            // the debounced level
  int lastReading;       // the raw level last seen
  uint32_t lastChangeMs; // when the raw level last changed
};

Taste tasten[] = {
  {ZW_PIN_BTN_B_POINT, 'B', buttons::Kind::PointForOpponent, ZW_BTN_B_ENABLED != 0, LOW, LOW, 0},
  {ZW_PIN_BTN_B_UNDO,  'B', buttons::Kind::Undo,             ZW_BTN_B_ENABLED != 0, LOW, LOW, 0},
  {ZW_PIN_BTN_A_POINT, 'A', buttons::Kind::PointForOpponent, ZW_BTN_A_ENABLED != 0, LOW, LOW, 0},
  {ZW_PIN_BTN_A_UNDO,  'A', buttons::Kind::Undo,             ZW_BTN_A_ENABLED != 0, LOW, LOW, 0},
};

bool aktiv(const Taste &t) { return t.enabled && t.pin >= 0; }

}  // namespace

void begin() {
  for (Taste &t : tasten) {
    if (!aktiv(t)) continue;
    pinMode(t.pin, INPUT_PULLDOWN);
    // Whatever the button is doing at boot is where it starts, so a button held
    // through a restart is not a press.
    t.stable = t.lastReading = digitalRead(t.pin);
    t.lastChangeMs = millis();
    Serial.printf("[buttons] half %c %s on GPIO%d\n", t.side, buttons::kindName(t.kind), t.pin);
  }
}

void tick(Handler onPress) {
  const uint32_t jetzt = millis();
  for (Taste &t : tasten) {
    if (!aktiv(t)) continue;
    const int v = digitalRead(t.pin);
    if (v != t.lastReading) {
      t.lastReading = v;
      t.lastChangeMs = jetzt;
    }
    if (v != t.stable && jetzt - t.lastChangeMs >= (uint32_t)ZW_BTN_DEBOUNCE_MS) {
      t.stable = v;
      // Acting on the press, not the release: a button that answers when it is
      // let go feels like one that did not work.
      if (v == HIGH && onPress) onPress({t.side, t.kind, buttons::Source::Wired});
    }
  }
}

}  // namespace wired
