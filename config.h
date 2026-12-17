#pragma once

#include <Arduino.h>

// Tech Datapad — board selection.
//
// Arduino IDE setup (both boards):
//   Board:            ESP32S3 Dev Module
//   USB CDC On Boot:  Enabled
//   USB Mode:         Hardware CDC and JTAG
//   Flash Size:       16MB (128Mb)
//   Partition Scheme: Huge APP (3MB No OTA/1MB SPIFFS)
//   PSRAM:            OPI PSRAM
//   Upload Speed:     921600
//   CPU Frequency:    240MHz
//   Library:          GFX Library for Arduino (already in this sketchbook)
//
// If upload never starts, hold BOOT, tap RESET, release BOOT, then upload.

#define BOARD_WS185 1  // Bench: Waveshare ESP32-S3-LCD-1.85, no touch, 360x360
#define BOARD_WS21 2   // Prop:  Waveshare ESP32-S3-Touch-LCD-2.1, 480x480

// Change this when you leave the bench display for the round touch board.
#ifndef DATAPAD_BOARD
#define DATAPAD_BOARD BOARD_WS185
#endif

#if !defined(ARDUINO_ESP32S3_DEV)
#error "Tools > Board must be ESP32S3 Dev Module."
#endif

#if DATAPAD_BOARD != BOARD_WS185 && DATAPAD_BOARD != BOARD_WS21
#error "DATAPAD_BOARD must be BOARD_WS185 or BOARD_WS21."
#endif

static constexpr uint32_t DP_IDLE_MS = 25000;
static constexpr uint8_t DP_BACKLIGHT = 210;

#if DATAPAD_BOARD == BOARD_WS185

#define DP_BOARD_NAME "Waveshare ESP32-S3-LCD-1.85 (no touch)"
#define DP_WIDTH 360
#define DP_HEIGHT 360
#define DP_HAS_TOUCH 0

// TCA9554 expander. LCD reset is EXIO2 (port bit 1). Backlight is a direct GPIO.
#define DP_I2C_SDA 11
#define DP_I2C_SCL 10
#define DP_EX_LCD_RST 1
#define DP_BL_PIN 5

// BOOT runs the menu. PWR is the momentary soft-power button. An
// external momentary switch wires across that same button. GPIO7 holds
// the pack on after the press is released. A two-second press drops it.
#define DP_BTN_BOOT 0
#define DP_BTN_PWR 6
#define DP_PWR_HOLD 7
#define DP_PWR_OFF_MS 2000

#elif DATAPAD_BOARD == BOARD_WS21

#define DP_BOARD_NAME "Waveshare ESP32-S3-Touch-LCD-2.1"
#define DP_WIDTH 480
#define DP_HEIGHT 480
#define DP_HAS_TOUCH 1

// Shared I2C: TCA9554 at 0x20, CST820 touch, QMI8658 IMU.
// Waveshare EXIO1 is port bit 0. LCD CS is EXIO3 (bit 2), not a GPIO.
// GPIO42 is the TF card data line.
#define DP_I2C_SDA 15
#define DP_I2C_SCL 7
#define DP_EX_LCD_RST 0
#define DP_EX_TP_RST 1
#define DP_EX_LCD_CS 2
#define DP_SPI_SCK 2
#define DP_SPI_SDA 1
#define DP_BL_PIN 6
#define DP_TOUCH_ADDR 0x15
#define DP_TOUCH_INT 16
#define DP_IMU_ADDR 0x6B
#define DP_IMU_REG_CTRL7 0x08
#define DP_BTN_BOOT -1
#define DP_BTN_PWR -1

// 12-pin header pin 12, labeled IO0. Momentary switch to GND.
#define DP_PWR_BTN 0
#define DP_PWR_HOLD_MS 1500
#define DP_BAT_ADC 4
#define DP_BAT_SCALE 3.0f
#define DP_BAT_CRITICAL_V 3.15f
// Below this the divider is open: no pack, or the BMS has already disconnected.
#define DP_BAT_ABSENT_V 2.50f

// Parallel RGB565, matching the Waveshare ST7701 wiring. B0 is data0.
#define DP_RGB_DE 40
#define DP_RGB_VSYNC 39
#define DP_RGB_HSYNC 38
#define DP_RGB_PCLK 41
#define DP_RGB_R0 46
#define DP_RGB_R1 3
#define DP_RGB_R2 8
#define DP_RGB_R3 18
#define DP_RGB_R4 17
#define DP_RGB_G0 14
#define DP_RGB_G1 13
#define DP_RGB_G2 12
#define DP_RGB_G3 11
#define DP_RGB_G4 10
#define DP_RGB_G5 9
#define DP_RGB_B0 5
#define DP_RGB_B1 45
#define DP_RGB_B2 48
#define DP_RGB_B3 47
#define DP_RGB_B4 21

// Porches from the Waveshare panel config. Polarity 0 keeps H/VSYNC idle low.
#define DP_RGB_H_FRONT 50
#define DP_RGB_H_PULSE 8
#define DP_RGB_H_BACK 10
#define DP_RGB_V_FRONT 8
#define DP_RGB_V_PULSE 3
#define DP_RGB_V_BACK 8
#define DP_RGB_PCLK_HZ 16000000
#define DP_RGB_BIG_ENDIAN 0

#endif
