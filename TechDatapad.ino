// Tech Datapad
// Original round-screen firmware for Arduino IDE.
// Screen list follows the Bad Batch datapad tools. Drawing, pins, and
// navigation are written for the two ESP32-S3 boards below.
//
// Board selection is the DATAPAD_BOARD line in config.h.
//   BOARD_WS185  Waveshare ESP32-S3-LCD-1.85, no touch  (bench, default)
//   BOARD_WS21   Waveshare ESP32-S3-Touch-LCD-2.1       (480x480 prop)
//
// Tools > Board > ESP32S3 Dev Module
// Tools > USB CDC On Boot > Enabled
// Tools > USB Mode > Hardware CDC and JTAG
// Tools > Flash Size > 16MB (128Mb)
// Tools > Partition Scheme > Huge APP (3MB No OTA/1MB SPIFFS)
// Tools > PSRAM > OPI PSRAM
// Tools > Upload Speed > 921600
//
// Library (Library Manager, already in this sketchbook):
//   GFX Library for Arduino
//
// Bench controls, 1.85, no touch:
//   PWR press       battery on
//   PWR hold        battery off after 2 seconds
//   BOOT tap        next item, or the next screen
//   BOOT hold       open the highlighted tool, or return to the menu
// Prop controls, 2.1, touch, pack stays connected:
//   IO0 press       wake from sleep
//   IO0 hold        sleep after 1.5 seconds
// Serial monitor at 115200: n next, s select, b back.
// Operating notes are in INSTRUCTIONS.md.

#include "app.h"
#include "power.h"
#include "power_manager.h"

void setup() {
  // 1.85: hold the pack on before anything else. A momentary press
  // starts that board, and GPIO7 keeps it on after the button is released.
  powerBegin();
  Serial.begin(115200);
  // 2.1: the pack stays connected. A low cell goes back to sleep
  // before the backlight and the panel are started.
  powerManagerBegin();
  delay(250);
  appBegin();
}

void loop() { appLoop(); }
