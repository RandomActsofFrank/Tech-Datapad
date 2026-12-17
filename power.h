#pragma once

// 1.85 battery hold. USB power does not use this pin.
// High keeps the pack connected after the momentary button is released.
void powerBegin();
void powerHold(bool on);
