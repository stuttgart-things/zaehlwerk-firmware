#pragma once

#include "buttons.h"

// The buttons wired to the board itself (include/config.h for the pins).
//
// Polled from loop(), debounced, and handed on as a buttons::Event the moment a
// button goes down — the same event the page's buttons and the radio buttons
// produce, so nothing after this knows a wire was involved but the log.
namespace wired {

using Handler = void (*)(const buttons::Event &);

void begin();
void tick(Handler onPress);

}  // namespace wired
