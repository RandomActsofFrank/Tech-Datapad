#pragma once

#include <Arduino_GFX_Library.h>

bool displayBegin();
Arduino_GFX *displayGfx();
void displayBacklight(bool on);
// ST7701 display-off and sleep-in. Does not pulse LCD reset.
void displayPanelSleep();
