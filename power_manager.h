#pragma once

// Prop board power. The pack stays connected. A momentary button on
// GPIO0 sleeps the ESP32-S3, and the same button wakes it. The cell's
// BMS is the low-voltage cutoff.
float readBatteryVoltage();
void powerManagerBegin();
void powerManagerPoll();
void enterDeepSleep();
