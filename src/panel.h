// nisaflasher — the box's physical controls: one push button (active low, to
// GND) and one WS2812 RGB LED.
#pragma once
#include <Arduino.h>
#include "nisa_logic.h"

void panelBegin(int buttonPin, int rgbPin);
// Call every loop(). busy = an operation is running; lastResult: -1 none yet,
// 0 last operation failed, 1 last operation succeeded.
void panelTick(bool busy, int lastResult);
// Returns a completed press once (then Press::none until the next one).
Press panelTakePress();
