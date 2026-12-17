#pragma once

#include <stdint.h>

// Same tool list as the Mega datapad, laid out for a round glass.
enum ScreenId : uint8_t {
  SCR_STANDBY = 0,
  SCR_MENU,
  SCR_DLH,  // door lock
  SCR_CST,  // comm signal
  SCR_FCC,  // chain codes
  SCR_RSC,  // rear axle
  SCR_CPU,  // cannon power
  SCR_ET,   // enemy targets
  SCR_EC,   // explosive charges
  SCR_SD,   // spice detector
  SCR_LA,   // lifeform analyzer
  SCR_ICD,  // inhibitor chip
  SCR_COUNT
};

void screenEnter(uint8_t id);
void screenDraw(uint8_t id, uint32_t elapsedMs, uint8_t menuIndex);
const char *screenCode(uint8_t id);
const char *screenTitle(uint8_t id);

// -1 is the center (back). -2 is outside the dial. 0..9 are the tools.
int screenMenuHit(int x, int y);
