#pragma once

#include <Arduino.h>

enum InputKind : uint8_t { IN_NONE = 0, IN_NEXT, IN_OK, IN_BACK, IN_TAP, IN_POWER };

struct InputEvent {
  InputKind kind;
  int16_t x;
  int16_t y;
};

void inputBegin();
InputEvent inputPoll();
