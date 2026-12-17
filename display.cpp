#include "display.h"

#include "config.h"
#include "expander.h"

#include "driver/gpio.h"

#include <initializer_list>

static Arduino_GFX *sPanel = nullptr;
static Arduino_Canvas *sCanvas = nullptr;
static Arduino_GFX *sGfx = nullptr;

#if DATAPAD_BOARD == BOARD_WS185
static Arduino_DataBus *sBus = nullptr;
#endif

#if DATAPAD_BOARD == BOARD_WS21
static Arduino_ESP32RGBPanel *sRgb = nullptr;

static void spiBit(bool level) {
  digitalWrite(DP_SPI_SDA, level ? HIGH : LOW);
  digitalWrite(DP_SPI_SCK, HIGH);
  digitalWrite(DP_SPI_SCK, LOW);
}

// 9-bit 3-wire SPI: leading bit is D/C (0 = command), then 8 data bits, MSB first.
static void spi9(bool isData, uint8_t value) {
  spiBit(isData);
  for (uint8_t mask = 0x80; mask != 0; mask >>= 1) {
    spiBit((value & mask) != 0);
  }
}

static void panelCmd(uint8_t cmd, std::initializer_list<uint8_t> data, uint16_t waitMs = 0) {
  expanderWrite(DP_EX_LCD_CS, LOW);
  spi9(false, cmd);
  for (uint8_t byte : data) {
    spi9(true, byte);
  }
  expanderWrite(DP_EX_LCD_CS, HIGH);
  if (waitMs != 0) {
    delay(waitMs);
  }
}

static void st7701Init() {
  pinMode(DP_SPI_SCK, OUTPUT);
  pinMode(DP_SPI_SDA, OUTPUT);
  digitalWrite(DP_SPI_SCK, LOW);
  digitalWrite(DP_SPI_SDA, LOW);
  expanderPinMode(DP_EX_LCD_CS, OUTPUT);
  expanderWrite(DP_EX_LCD_CS, HIGH);

  // Vendor sequence for the 480x480 round ST7701 used on this board.
  panelCmd(0xFF, {0x77, 0x01, 0x00, 0x00, 0x10});
  panelCmd(0xC0, {0x3B, 0x00});
  panelCmd(0xC1, {0x0B, 0x02});
  panelCmd(0xC2, {0x07, 0x02});
  panelCmd(0xCC, {0x10});
  panelCmd(0xCD, {0x08});
  panelCmd(0xB0, {0x00, 0x11, 0x16, 0x0E, 0x11, 0x06, 0x05, 0x09, 0x08, 0x21, 0x06, 0x13, 0x10, 0x29, 0x31, 0x18});
  panelCmd(0xB1, {0x00, 0x11, 0x16, 0x0E, 0x11, 0x07, 0x05, 0x09, 0x09, 0x21, 0x05, 0x13, 0x11, 0x2A, 0x31, 0x18});
  panelCmd(0xFF, {0x77, 0x01, 0x00, 0x00, 0x11});
  panelCmd(0xB0, {0x6D});
  panelCmd(0xB1, {0x37});
  panelCmd(0xB2, {0x81});
  panelCmd(0xB3, {0x80});
  panelCmd(0xB5, {0x43});
  panelCmd(0xB7, {0x85});
  panelCmd(0xB8, {0x20});
  panelCmd(0xC1, {0x78});
  panelCmd(0xC2, {0x78});
  panelCmd(0xD0, {0x88});
  panelCmd(0xE0, {0x00, 0x00, 0x02});
  panelCmd(0xE1, {0x03, 0xA0, 0x00, 0x00, 0x04, 0xA0, 0x00, 0x00, 0x00, 0x20, 0x20});
  panelCmd(0xE2, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00});
  panelCmd(0xE3, {0x00, 0x00, 0x11, 0x00});
  panelCmd(0xE4, {0x22, 0x00});
  panelCmd(0xE5, {0x05, 0xEC, 0xA0, 0xA0, 0x07, 0xEE, 0xA0, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00});
  panelCmd(0xE6, {0x00, 0x00, 0x11, 0x00});
  panelCmd(0xE7, {0x22, 0x00});
  panelCmd(0xE8, {0x06, 0xED, 0xA0, 0xA0, 0x08, 0xEF, 0xA0, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00});
  panelCmd(0xEB, {0x00, 0x00, 0x40, 0x40, 0x00, 0x00, 0x00});
  panelCmd(0xED, {0xFF, 0xFF, 0xFF, 0xBA, 0x0A, 0xBF, 0x45, 0xFF, 0xFF, 0x54, 0xFB, 0xA0, 0xAB, 0xFF, 0xFF, 0xFF});
  panelCmd(0xEF, {0x10, 0x0D, 0x04, 0x08, 0x3F, 0x1F});
  panelCmd(0xFF, {0x77, 0x01, 0x00, 0x00, 0x13});
  panelCmd(0xEF, {0x08});
  panelCmd(0xFF, {0x77, 0x01, 0x00, 0x00, 0x00});
  panelCmd(0x36, {0x00});
  panelCmd(0x3A, {0x66});
  panelCmd(0x11, {}, 480);
  panelCmd(0x20, {}, 120);
  panelCmd(0x29, {});
}

void displayPanelSleep() {
  if (!expanderFound()) {
    expanderBegin(DP_I2C_SDA, DP_I2C_SCL);
  }
  pinMode(DP_SPI_SCK, OUTPUT);
  pinMode(DP_SPI_SDA, OUTPUT);
  digitalWrite(DP_SPI_SCK, LOW);
  digitalWrite(DP_SPI_SDA, LOW);
  expanderPinMode(DP_EX_LCD_CS, OUTPUT);
  expanderWrite(DP_EX_LCD_CS, HIGH);
  // 0x28 display off, 0x10 sleep in. Reset stays where it is.
  panelCmd(0x28, {}, 20);
  panelCmd(0x10, {}, 120);
}
#endif

#if DATAPAD_BOARD != BOARD_WS21
void displayPanelSleep() {}
#endif

// A low-rate backlight pulse reads as a fast flicker across the whole glass.
void displayBacklight(bool on) {
  gpio_hold_dis((gpio_num_t)DP_BL_PIN);
  gpio_deep_sleep_hold_dis();
  pinMode(DP_BL_PIN, OUTPUT);
  digitalWrite(DP_BL_PIN, on ? HIGH : LOW);
}

#if DATAPAD_BOARD == BOARD_WS185
// Floating I2S clocks make the PCM5101 tick. Held low, it powers down.
static void quietSpeaker() {
  pinMode(47, OUTPUT);
  pinMode(38, OUTPUT);
  pinMode(48, OUTPUT);
  digitalWrite(47, LOW);
  digitalWrite(38, LOW);
  digitalWrite(48, LOW);
}
#endif

static void presentThroughBuffer() {
  sCanvas = new Arduino_Canvas(sPanel->width(), sPanel->height(), sPanel);
  if (sCanvas != nullptr && sCanvas->begin(GFX_SKIP_OUTPUT_BEGIN)) {
    sGfx = sCanvas;
    Serial.println("Frame buffer ready.");
    return;
  }
  Serial.println("Frame buffer unavailable. Drawing direct to the panel.");
  sGfx = sPanel;
}

bool displayBegin() {
#if DATAPAD_BOARD == BOARD_WS185
  quietSpeaker();
#endif
  Serial.printf("Flash %u  PSRAM %u\n", (unsigned)ESP.getFlashChipSize(), (unsigned)ESP.getPsramSize());
  if (ESP.getPsramSize() == 0) {
    Serial.println("PSRAM is off. Set Tools > PSRAM to OPI PSRAM and upload again.");
  }

  const bool haveExpander = expanderBegin(DP_I2C_SDA, DP_I2C_SCL);
  expanderScan();
  if (!haveExpander) {
    Serial.println("TCA9554 not found. Panel reset was skipped.");
  } else {
    expanderPinMode(DP_EX_LCD_RST, OUTPUT);
    expanderWrite(DP_EX_LCD_RST, LOW);
    delay(20);
    expanderWrite(DP_EX_LCD_RST, HIGH);
    delay(120);
  }

#if DATAPAD_BOARD == BOARD_WS21
  if (haveExpander) {
    expanderPinMode(DP_EX_TP_RST, OUTPUT);
    expanderWrite(DP_EX_TP_RST, LOW);
    delay(30);
    expanderWrite(DP_EX_TP_RST, HIGH);
    delay(50);
    st7701Init();
  }
  pinMode(DP_TOUCH_INT, INPUT_PULLUP);

  sRgb = new Arduino_ESP32RGBPanel(
      DP_RGB_DE, DP_RGB_VSYNC, DP_RGB_HSYNC, DP_RGB_PCLK, DP_RGB_R0, DP_RGB_R1, DP_RGB_R2, DP_RGB_R3,
      DP_RGB_R4, DP_RGB_G0, DP_RGB_G1, DP_RGB_G2, DP_RGB_G3, DP_RGB_G4, DP_RGB_G5, DP_RGB_B0, DP_RGB_B1,
      DP_RGB_B2, DP_RGB_B3, DP_RGB_B4, 0, DP_RGB_H_FRONT, DP_RGB_H_PULSE, DP_RGB_H_BACK, 0, DP_RGB_V_FRONT,
      DP_RGB_V_PULSE, DP_RGB_V_BACK, 0, DP_RGB_PCLK_HZ, DP_RGB_BIG_ENDIAN, 0, 0, DP_WIDTH * 10);
  sPanel = new Arduino_RGB_Display(DP_WIDTH, DP_HEIGHT, sRgb, 0, true);
  if (!sPanel->begin()) {
    Serial.println("RGB panel failed to start.");
    return false;
  }
#else
  // QSPI: CS, SCK, D0, D1, D2, D3. Reset is the expander pin above.
  sBus = new Arduino_ESP32QSPI(21, 40, 46, 45, 42, 41, false);
  sPanel = new Arduino_ST77916(sBus, GFX_NOT_DEFINED, 0, true, DP_WIDTH, DP_HEIGHT);
  if (!sPanel->begin(40000000)) {
    Serial.println("ST77916 failed to start.");
    return false;
  }
#endif

  presentThroughBuffer();
  displayBacklight(true);

  const int cx = sGfx->width() / 2;
  const int cy = sGfx->height() / 2;
  const int radius = min(cx, cy) - 8;
  sGfx->fillScreen(0x0000);
  sGfx->drawCircle(cx, cy, radius, 0x07FF);
  sGfx->drawCircle(cx, cy, radius - 6, 0x0326);
  sGfx->setTextWrap(false);
  sGfx->setTextSize(3);
  sGfx->setTextColor(0x07FF);
  sGfx->setCursor(cx - 36, cy - 12);
  sGfx->print("TECH");
  sGfx->flush(true);
  delay(300);
  return true;
}

Arduino_GFX *displayGfx() { return sGfx; }
