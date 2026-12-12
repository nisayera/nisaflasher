#include "panel.h"

static int gBtn = -1, gRgb = -1;
static bool gIsRgb = true;
static bool gDown = false;
static uint32_t gDownAt = 0;
static Press gPending = Press::none;
static uint32_t gLastColor = 0xFFFFFFFF;

static void writeRgb(uint32_t c) {
  if (gRgb < 0 || c == gLastColor) return;
  gLastColor = c;
  // ~1/6 brightness: bright enough through a light pipe, not blinding.
  uint8_t r = ((c >> 16) & 0xFF) / 6, g = ((c >> 8) & 0xFF) / 6, b = (c & 0xFF) / 6;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  rgbLedWrite(gRgb, r, g, b);
#else
  neopixelWrite(gRgb, r, g, b);
#endif
}

void panelBegin(int buttonPin, int ledPin, bool ledIsRgb) {
  gBtn = buttonPin;
  gRgb = ledPin;
  gIsRgb = ledIsRgb;
  if (gBtn >= 0) pinMode(gBtn, INPUT_PULLUP);
  if (!gIsRgb && gRgb >= 0) { pinMode(gRgb, OUTPUT); digitalWrite(gRgb, LOW); }
  else writeRgb(0x0000FF);
}

void panelTick(bool busy, int lastResult) {
  uint32_t now = millis();
  bool down = gBtn >= 0 && digitalRead(gBtn) == LOW;
  if (down && !gDown) { gDown = true; gDownAt = now; }
  if (!down && gDown) {
    gDown = false;
    if (!busy) gPending = classifyPress(now - gDownAt);
  }

  LedState s;
  if (busy) s = LedState::busy;
  else if (gDown && now - gDownAt >= LONG_PRESS_MS) s = LedState::armed;
  else if (lastResult == 1) s = LedState::ok;
  else if (lastResult == 0) s = LedState::error;
  else s = LedState::idle;
  if (gIsRgb) writeRgb(ledColor(s, now));
  else if (gRgb >= 0) digitalWrite(gRgb, monoLed(s, now) ? HIGH : LOW);
}

Press panelTakePress() {
  Press p = gPending;
  gPending = Press::none;
  return p;
}
