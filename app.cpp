#include "app.h"

#include "config.h"
#include "display.h"
#include "input.h"
#include "power.h"
#include "power_manager.h"
#include "screens.h"
#include "ui.h"

static uint8_t sScreen = SCR_STANDBY;
static uint8_t sMenu = 0;
static uint32_t sEntered = 0;
static uint32_t sLastInput = 0;
static uint32_t sLastDraw = 0;
static uint32_t sFrames = 0;
static uint32_t sFpsMark = 0;

static void show(uint8_t id) {
  sScreen = id;
  sEntered = millis();
  sLastInput = sEntered;
  sLastDraw = sEntered;
  screenEnter(id);
  screenDraw(id, 0, sMenu);
  Serial.printf("screen %s  %s\n", screenCode(id), screenTitle(id));
}

static void openMenuItem() { show((uint8_t)(SCR_DLH + sMenu)); }

static void nextThing() {
  sLastInput = millis();
  if (sScreen == SCR_STANDBY) {
    show(SCR_MENU);
    return;
  }
  if (sScreen == SCR_MENU) {
    sMenu = (uint8_t)((sMenu + 1) % 10);
    screenDraw(SCR_MENU, 0, sMenu);
    sLastDraw = millis();
    Serial.printf("menu %s\n", screenCode(SCR_DLH + sMenu));
    return;
  }
  uint8_t next = (uint8_t)(sScreen + 1);
  if (next > SCR_ICD) {
    next = SCR_DLH;
  }
  sMenu = (uint8_t)(next - SCR_DLH);
  show(next);
}

static void activate() {
  sLastInput = millis();
  if (sScreen == SCR_STANDBY) {
    show(SCR_MENU);
  } else if (sScreen == SCR_MENU) {
    openMenuItem();
  } else {
    show(SCR_MENU);
  }
}

static void back() {
  sLastInput = millis();
  if (sScreen == SCR_MENU) {
    show(SCR_STANDBY);
  } else if (sScreen != SCR_STANDBY) {
    show(SCR_STANDBY);
  }
}

static bool powerButtonDown() {
#if defined(DP_BTN_PWR)
  return DP_BTN_PWR >= 0 && digitalRead(DP_BTN_PWR) == LOW;
#else
  return false;
#endif
}

static void softPowerOff() {
  uiBackground();
  uiTextCenter("OFF", uiCy(), 3, UI_AMBER);
  if (displayGfx() != nullptr) {
    displayGfx()->flush(true);
  }
  delay(180);
  displayBacklight(false);
  powerHold(false);
  Serial.println("Battery hold released.");
  while (powerButtonDown()) {
    delay(20);
  }
  // On the pack, releasing the button removes power and the CPU stops.
  // USB keeps the rail up, so wait here until the next press.
  Serial.println("Still running, so USB is powering the board. Press PWR to turn on.");
  while (!powerButtonDown()) {
    delay(20);
  }
  powerHold(true);
  while (powerButtonDown()) {
    delay(20);
  }
  delay(40);
  displayBacklight(true);
  show(SCR_STANDBY);
}

static void onTap(int x, int y) {
  sLastInput = millis();
  if (sScreen == SCR_STANDBY) {
    show(SCR_MENU);
    return;
  }
  if (sScreen != SCR_MENU) {
    show(SCR_MENU);
    return;
  }
  const int hit = screenMenuHit(x, y);
  if (hit >= 0 && hit < 10) {
    sMenu = (uint8_t)hit;
    openMenuItem();
  } else if (hit == -1) {
    show(SCR_STANDBY);
  }
}

void appBegin() {
  Serial.println();
  Serial.println("Tech Datapad");
  Serial.println(DP_BOARD_NAME);
  if (!displayBegin()) {
    Serial.println("Display init failed. Check the board line in config.h and the IDE PSRAM setting.");
    while (true) {
      delay(1000);
    }
  }
  uiBegin();
  inputBegin();
  sFpsMark = millis();
  show(SCR_STANDBY);
}

void appLoop() {
  powerManagerPoll();
  const InputEvent event = inputPoll();
  if (event.kind == IN_NEXT) {
    nextThing();
  } else if (event.kind == IN_OK) {
    activate();
  } else if (event.kind == IN_BACK) {
    back();
  } else if (event.kind == IN_TAP) {
    onTap(event.x, event.y);
  } else if (event.kind == IN_POWER) {
    softPowerOff();
    return;
  }

  const uint32_t now = millis();
  if (sScreen != SCR_STANDBY && (now - sLastInput) > DP_IDLE_MS) {
    show(SCR_STANDBY);
    return;
  }
  if ((now - sLastDraw) >= 50) {
    sLastDraw = now;
    screenDraw(sScreen, now - sEntered, sMenu);
    sFrames++;
  }
  if ((now - sFpsMark) >= 5000) {
    Serial.printf("fps %u  screen %s\n", (unsigned)(sFrames / 5), screenCode(sScreen));
    sFrames = 0;
    sFpsMark = now;
  }
  delay(1);
}
