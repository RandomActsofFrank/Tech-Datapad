#pragma once

#include <Arduino.h>

// TCA9554 at 0x20. Both Waveshare boards reset the panel through this chip.
bool expanderBegin(int sda, int scl);
bool expanderFound();
void expanderScan();
void expanderPinMode(uint8_t pin, uint8_t mode);
void expanderWrite(uint8_t pin, uint8_t level);
