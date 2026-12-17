#include "input.h"

#include "config.h"

#include <Wire.h>

struct Key {
  int pin;
  bool down;
  uint32_t downMs;
  bool held;
};

static Key sBoot = {DP_BTN_BOOT, false, 0, false};
static Key sPwr = {DP_BTN_PWR, false, 0, false};
static bool sPwrArm = false;
static bool sTouchWasDown = false;

static void armKey(Key &key) {
  if (key.pin < 0) {
    return;
  }
  pinMode(key.pin, INPUT_PULLUP);
  key.down = digitalRead(key.pin) == LOW;
  key.downMs = millis();
  key.held = key.down;
}

static void serviceKey(Key &key, bool &tap, bool &hold) {
  if (key.pin < 0) {
    return;
  }
  const bool low = digitalRead(key.pin) == LOW;
  const uint32_t now = millis();
  if (low && !key.down) {
    key.down = true;
    key.downMs = now;
    key.held = false;
  } else if (low && key.down && !key.held && (now - key.downMs) > 550) {
    key.held = true;
    hold = true;
  } else if (!low && key.down) {
    if (!key.held && (now - key.downMs) > 40) {
      tap = true;
    }
    key.down = false;
  }
}

#if DP_HAS_TOUCH
static bool readTouch(int16_t &x, int16_t &y) {
  Wire.beginTransmission(DP_TOUCH_ADDR);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom((int)DP_TOUCH_ADDR, 5) != 5) {
    return false;
  }
  const uint8_t fingers = Wire.read();
  const uint8_t xh = Wire.read();
  const uint8_t xl = Wire.read();
  const uint8_t yh = Wire.read();
  const uint8_t yl = Wire.read();
  if (fingers == 0 || fingers > 2) {
    return false;
  }
  x = (int16_t)(((xh & 0x0F) << 8) | xl);
  y = (int16_t)(((yh & 0x0F) << 8) | yl);
  if (x < 0 || y < 0 || x >= DP_WIDTH || y >= DP_HEIGHT) {
    return false;
  }
  return true;
}
#endif

void inputBegin() {
  armKey(sBoot);
  armKey(sPwr);
  // The press that turned the pack on is still down. Wait for that
  // release before a later hold is allowed to turn the pack off.
  sPwrArm = sPwr.pin >= 0 && !sPwr.down;
#if DATAPAD_BOARD == BOARD_WS21
  Serial.println("Controls: tap the glass. Hold IO0 for 1.5 seconds to sleep.");
  Serial.println("Serial: n next, s select, b back");
#else
  Serial.println("Controls: BOOT tap = next, BOOT hold = open/back");
  Serial.println("PWR press = battery on, PWR hold 2 seconds = battery off. Serial: n next, s select, b back");
#endif
}

InputEvent inputPoll() {
  InputEvent event = {IN_NONE, 0, 0};
  bool bootTap = false;
  bool bootHold = false;
  bool pwrTap = false;
  bool pwrHold = false;
  serviceKey(sBoot, bootTap, bootHold);
  serviceKey(sPwr, pwrTap, pwrHold);
  (void)pwrTap;
  (void)pwrHold;

  if (bootHold) {
    event.kind = IN_OK;
  } else if (bootTap) {
    event.kind = IN_NEXT;
  }

#if DP_HAS_TOUCH
  int16_t x = 0;
  int16_t y = 0;
  const bool down = readTouch(x, y);
  if (down && !sTouchWasDown && event.kind == IN_NONE) {
    event.kind = IN_TAP;
    event.x = x;
    event.y = y;
  }
  sTouchWasDown = down;
#endif

  while (Serial.available() > 0) {
    const char ch = (char)Serial.read();
    if (ch == 'n' || ch == 'N') {
      event.kind = IN_NEXT;
    } else if (ch == 's' || ch == 'S' || ch == '\r') {
      event.kind = IN_OK;
    } else if (ch == 'b' || ch == 'B') {
      event.kind = IN_BACK;
    }
  }

#if defined(DP_PWR_OFF_MS)
  if (sPwr.pin >= 0) {
    if (!sPwr.down) {
      sPwrArm = true;
    } else if (sPwrArm && (millis() - sPwr.downMs) >= DP_PWR_OFF_MS) {
      event.kind = IN_POWER;
    }
  }
#endif
  return event;
}
