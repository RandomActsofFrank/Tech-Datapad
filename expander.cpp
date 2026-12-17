#include "expander.h"

#include <Wire.h>

static constexpr uint8_t EX_ADDR = 0x20;
static constexpr uint8_t EX_REG_OUT = 0x01;
static constexpr uint8_t EX_REG_CFG = 0x03;

static bool sFound = false;
static uint8_t sOut = 0xFF;
static uint8_t sCfg = 0xFF;

static bool writeReg(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(EX_ADDR);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool expanderBegin(int sda, int scl) {
  Wire.begin(sda, scl);
  Wire.setClock(400000);
  Wire.setTimeOut(20);

  Wire.beginTransmission(EX_ADDR);
  sFound = Wire.endTransmission() == 0;
  if (!sFound) {
    return false;
  }

  // Outputs default high: reset released, chip-select released.
  sOut = 0xFF;
  sCfg = 0xFF;
  writeReg(EX_REG_OUT, sOut);
  writeReg(EX_REG_CFG, sCfg);
  return true;
}

bool expanderFound() { return sFound; }

void expanderScan() {
  Serial.print("I2C:");
  uint8_t count = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf(" 0x%02X", addr);
      count++;
    }
  }
  if (count == 0) {
    Serial.print(" none");
  }
  Serial.println();
}

void expanderPinMode(uint8_t pin, uint8_t mode) {
  if (!sFound || pin > 7) {
    return;
  }
  if (mode == OUTPUT) {
    writeReg(EX_REG_OUT, sOut);
    sCfg &= (uint8_t) ~(1U << pin);
  } else {
    sCfg |= (uint8_t)(1U << pin);
  }
  writeReg(EX_REG_CFG, sCfg);
}

void expanderWrite(uint8_t pin, uint8_t level) {
  if (!sFound || pin > 7) {
    return;
  }
  if (level) {
    sOut |= (uint8_t)(1U << pin);
  } else {
    sOut &= (uint8_t) ~(1U << pin);
  }
  writeReg(EX_REG_OUT, sOut);
}
