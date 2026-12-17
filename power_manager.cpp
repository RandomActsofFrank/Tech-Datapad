#include "power_manager.h"

#include "config.h"
#include "display.h"

#include <Wire.h>

#if DATAPAD_BOARD == BOARD_WS21
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_sleep.h"

static bool sArm = false;
static bool sDown = false;
static uint32_t sDownMs = 0;

static void peripheralsOff() {
  Wire.beginTransmission(DP_TOUCH_ADDR);
  Wire.write(0xA5);
  Wire.write(0x03);
  Wire.endTransmission();

  Wire.beginTransmission(DP_IMU_ADDR);
  Wire.write(DP_IMU_REG_CTRL7);
  Wire.write(0x00);
  Wire.endTransmission();
}
#endif

float readBatteryVoltage() {
#if DATAPAD_BOARD == BOARD_WS21
  pinMode(DP_BAT_ADC, INPUT);
  analogSetPinAttenuation(DP_BAT_ADC, ADC_11db);
  (void)analogReadMilliVolts(DP_BAT_ADC);
  delay(2);
  const int pinMv = analogReadMilliVolts(DP_BAT_ADC);
  return (pinMv * DP_BAT_SCALE) / 1000.0f;
#else
  return 0.0f;
#endif
}

void powerManagerBegin() {
#if DATAPAD_BOARD == BOARD_WS21
  gpio_hold_dis((gpio_num_t)DP_BL_PIN);
  gpio_deep_sleep_hold_dis();

  pinMode(DP_PWR_BTN, INPUT_PULLUP);
  // The press that woke the chip is still down. A hold only counts
  // after that press is released.
  sDown = digitalRead(DP_PWR_BTN) == LOW;
  sDownMs = millis();
  sArm = !sDown;

  const float volts = readBatteryVoltage();
  Serial.printf("Battery %.2f V\n", volts);
  if (volts >= DP_BAT_ABSENT_V && volts < DP_BAT_CRITICAL_V) {
    Serial.println("Battery is below 3.15 V. Sleeping before the BMS opens.");
    enterDeepSleep();
  }
#else
  (void)0;
#endif
}

void powerManagerPoll() {
#if DATAPAD_BOARD == BOARD_WS21
  const bool down = digitalRead(DP_PWR_BTN) == LOW;
  if (!sArm) {
    if (!down) {
      sArm = true;
      sDown = false;
    }
    return;
  }
  if (down && !sDown) {
    sDown = true;
    sDownMs = millis();
  } else if (!down) {
    sDown = false;
  } else if ((millis() - sDownMs) >= DP_PWR_HOLD_MS) {
    enterDeepSleep();
  }
#endif
}

void enterDeepSleep() {
#if DATAPAD_BOARD != BOARD_WS21
  Serial.println("Deep sleep is for the 2.1 prop board.");
  return;
#else
  Serial.println("Sleeping. Press IO0 to wake.");
  Serial.flush();

  ledcDetach(DP_BL_PIN);
  displayBacklight(false);
  gpio_set_level((gpio_num_t)DP_BL_PIN, 0);
  gpio_hold_en((gpio_num_t)DP_BL_PIN);
  gpio_deep_sleep_hold_en();

  displayPanelSleep();
  peripheralsOff();

  pinMode(DP_PWR_BTN, INPUT_PULLUP);
  while (digitalRead(DP_PWR_BTN) == LOW) {
    delay(10);
  }
  delay(100);

  rtc_gpio_pullup_en(GPIO_NUM_0);
  rtc_gpio_pulldown_dis(GPIO_NUM_0);
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);
  esp_deep_sleep_start();
#endif
}
