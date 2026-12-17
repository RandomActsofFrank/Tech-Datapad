#include "screens.h"

#include "config.h"
#include "display.h"
#include "ui.h"

#include <math.h>

static const char *const kCode[] = {"STBY", "MENU", "DLH", "CST", "FCC", "RSC",
                                    "CPU", "ET",  "EC",  "SD",  "LA",  "ICD"};

static const char *const kTitle[] = {
    "STANDBY",     "MAIN MENU",   "DOOR LOCK", "COMM SIGNAL", "CHAIN CODES", "REAR AXLE",
    "CANNON",      "TARGETS",     "CHARGES",   "SPICE",       "LIFEFORM",    "CHIP SCAN"};

static const char *const kMenuName[] = {"DOOR LOCK", "COMM LINK", "CHAIN CODE", "REAR AXLE", "CANNON",
                                        "TARGETS",   "CHARGES",   "SPICE",      "LIFEFORM",  "CHIP SCAN"};

static const char *const kChain[] = {"FORGE READY", "BLOCK 19-A", "HASH MATCH", "SIGN 04",   "KEY ACCEPT",
                                     "ROUTE CLEAR", "PAD LOCKED", "CLONE ID",   "WRITE CYCLE", "VERIFY OK"};

static const char *const kSpice[] = {"TRACE", "RESIDUE", "CLEAR", "SPIKE", "HOLD", "SAMPLE"};

const char *screenCode(uint8_t id) { return id < SCR_COUNT ? kCode[id] : "?"; }
const char *screenTitle(uint8_t id) { return id < SCR_COUNT ? kTitle[id] : "?"; }

void screenEnter(uint8_t) {}

int screenMenuHit(int x, int y) {
  const int dx = x - uiCx();
  const int dy = y - uiCy();
  const int distSq = dx * dx + dy * dy;
  const int inner = (uiRadius() * 38) / 100;
  const int outer = uiRadius();
  if (distSq <= inner * inner) {
    return -1;
  }
  if (distSq > outer * outer) {
    return -2;
  }
  int bucket = (int)(uiAngleFromTop(x, y) + 18.0f);
  if (bucket >= 360) {
    bucket -= 360;
  }
  return (bucket / 36) % 10;
}

static void drawFrame(const char *code, const char *title) {
  uiBackground();
  uiRing(uiRadius(), UI_CYAN);
  uiRing(uiRadius() - 5, UI_GRID);
  uiTextCenter(code, uiCy() - (uiRadius() * 58) / 100, 2, UI_CYAN);
  uiTextCenter(title, uiCy() - (uiRadius() * 40) / 100, 1, UI_AMBER);
}

static void drawStandby(uint32_t elapsed) {
  uiBackground();
  const int radius = uiRadius();
  uiRing(radius, UI_CYAN);
  uiRing((radius * 72) / 100, UI_GRID);
  uiRing((radius * 36) / 100, UI_GRID);
  const float deg = (elapsed % 4000) * (360.0f / 4000.0f);
  uiSpoke(deg, (radius * 36) / 100, (radius * 72) / 100, UI_CYAN);
  int x = 0;
  int y = 0;
  uiPolar(deg, (radius * 72) / 100, x, y);
  uiDot(x, y, 4, UI_AMBER);
  uiTextCenter("TECH", uiCy() - 8, 3, UI_CYAN);
  uiTextCenter("DATAPAD", uiCy() + 22, 1, UI_AMBER);
#if !DP_HAS_TOUCH
  uiTextCenter("BOOT NEXT", uiCy() + (radius * 48) / 100, 1, UI_GRID);
#else
  uiTextCenter("TAP TO OPEN", uiCy() + (radius * 48) / 100, 1, UI_GRID);
#endif
}

static void drawMenu(uint8_t index) {
  uiBackground();
  const int radius = uiRadius();
  uiFillWedge(index * 36.0f, 36.0f, radius - 2, UI_DIM);
  uiRing(radius, UI_CYAN);
  uiDot(uiCx(), uiCy(), (radius * 38) / 100, UI_BG);
  uiRing((radius * 38) / 100, UI_CYAN);

  for (uint8_t i = 0; i < 10; i++) {
    int x = 0;
    int y = 0;
    uiPolar(i * 36.0f, (radius * 68) / 100, x, y);
    uiTextAt(kCode[SCR_DLH + i], x, y, 1, i == index ? UI_AMBER : UI_CYAN);
  }
  uiTextCenter(kMenuName[index], uiCy() - 6, 2, UI_WHITE);
  uiTextCenter("OPEN", uiCy() + 16, 1, UI_AMBER);
}

static void drawDoor(uint32_t elapsed) {
  drawFrame("DLH", "DOOR LOCK");
  const float amount = (elapsed % 6000) / 6000.0f;
  uiRing((uiRadius() * 28) / 100, UI_CYAN);
  uiDot(uiCx(), uiCy() + 4, 8, amount > 0.92f ? UI_GREEN : UI_AMBER);
  uiBar(uiCy() + (uiRadius() * 36) / 100, (uiRadius() * 12) / 10, amount, UI_CYAN, UI_CYAN);
  uiTextCenter(amount > 0.92f ? "OPEN" : "CYCLING", uiCy() + (uiRadius() * 52) / 100, 2,
               amount > 0.92f ? UI_GREEN : UI_WHITE);

  char line[8];
  const int top = uiCy() - (uiRadius() * 22) / 100;
  for (int row = 0; row < 4; row++) {
    uint8_t bits = (uint8_t)((elapsed / 80) + row * 37);
    for (int col = 0; col < 5; col++) {
      line[col] = (bits & (1 << col)) ? '1' : '0';
    }
    line[5] = '\0';
    uiTextAt(line, uiCx() - (uiRadius() * 55) / 100, top + row * 16, 1, UI_GRID);
    uiTextAt(line, uiCx() + (uiRadius() * 55) / 100, top + row * 16, 1, UI_GRID);
  }
}

static void drawComm(uint32_t elapsed) {
  drawFrame("CST", "SIGNAL");
  const int radius = (uiRadius() * 46) / 100;
  uiRing(radius, UI_GRID);
  uiRing(radius / 2, UI_GRID);
  const float sweep = (elapsed % 3500) * (360.0f / 3500.0f);
  uiSpoke(sweep, 0, radius, UI_CYAN);
  const float blipDeg[3] = {40.0f, 160.0f, 250.0f};
  const float blipR[3] = {0.35f, 0.72f, 0.55f};
  for (int i = 0; i < 3; i++) {
    int x = 0;
    int y = 0;
    uiPolar(blipDeg[i], (int)(radius * blipR[i]), x, y);
    const bool lit = ((elapsed / 180 + (uint32_t)i) % 3) != 0;
    uiDot(x, y, 4, lit ? UI_AMBER : UI_RED);
  }
}

static void drawChain(uint32_t elapsed) {
  drawFrame("FCC", "FORGE");
  const int count = (int)(sizeof(kChain) / sizeof(kChain[0]));
  const int shift = (int)((elapsed / 140) % count);
  const int top = uiCy() - 28;
  for (int row = 0; row < 5; row++) {
    const char *line = kChain[(shift + row) % count];
    uiTextCenter(line, top + row * 16, 1, row == 2 ? UI_AMBER : UI_CYAN);
  }
}

static void drawAxle(uint32_t elapsed) {
  drawFrame("RSC", "STABILIZER");
  const uint32_t cycle = elapsed % 5200;
  const bool done = cycle > 4500;
  const int filled = done ? 9 : (int)((cycle * 9) / 4500);
  const int span = (uiRadius() * 13) / 10;
  const int gap = 4;
  const int seg = (span - gap * 8) / 9;
  const int origin = uiCx() - span / 2;
  const int y = uiCy() - 8;
  for (int i = 0; i < 9; i++) {
    const int x = origin + i * (seg + gap);
    const uint16_t color = i < filled ? (done ? UI_GREEN : UI_AMBER) : UI_GRID;
    displayGfx()->fillRoundRect(x, y, seg, 22, 3, color);
  }
  uiTextCenter(done ? "COMPLETE" : "REPAIRING", uiCy() + 36, 2, done ? UI_GREEN : UI_WHITE);
}

static void drawCannon(uint32_t elapsed) {
  drawFrame("CPU", "POWER");
  const float amount = (elapsed % 7000) / 7000.0f;
  uint16_t color = UI_RED;
  const char *state = "DEPLETED";
  if (amount > 0.78f) {
    color = UI_GREEN;
    state = "CHARGED";
  } else if (amount > 0.18f) {
    color = UI_AMBER;
    state = "CHARGING";
  }
  uiBar(uiCy() - 8, (uiRadius() * 13) / 10, amount, color, UI_CYAN);
  uiTextCenter(state, uiCy() + 28, 2, color);
  uiTextCenter("EMERGENCY", uiCy() + 52, 1, UI_WHITE);
}

static void drawTargets(uint32_t elapsed) {
  drawFrame("ET", "SCANNER");
  uiGrid(8, UI_GRID);
  uiRing((uiRadius() * 30) / 100, UI_CYAN);
  for (int i = 0; i < 4; i++) {
    const float deg = (i * 83.0f) + (elapsed / 30.0f);
    const int orbit = (uiRadius() * (28 + i * 12)) / 100;
    int x = 0;
    int y = 0;
    uiPolar(deg, orbit, x, y);
    uiDot(x, y, 5, (i & 1) ? UI_RED : UI_AMBER);
  }
  uiTextCenter("ACTIVE", uiCy() + (uiRadius() * 55) / 100, 1, UI_RED);
}

static void drawCharges(uint32_t elapsed) {
  drawFrame("EC", "CHARGES");
  const int radius = (uiRadius() * 34) / 100;
  uiRing(radius, UI_CYAN);
  uiRing((radius * 66) / 100, UI_GRID);
  uiRing((radius * 33) / 100, UI_AMBER);
  uiDot(uiCx(), uiCy(), 4, UI_RED);
  const float deg = (elapsed % 3000) * (360.0f / 3000.0f);
  int x = 0;
  int y = 0;
  uiPolar(deg, (radius * 66) / 100, x, y);
  uiDot(x, y, 5, UI_WHITE);
}

static void drawSpice(uint32_t elapsed) {
  drawFrame("SD", "DETECTOR");
  const int count = (int)(sizeof(kSpice) / sizeof(kSpice[0]));
  const int which = (int)((elapsed / 400) % count);
  uiTextCenter(kSpice[which], uiCy() - 4, 3, which == 3 ? UI_RED : UI_AMBER);
  const float amount = 0.25f + 0.6f * (0.5f + 0.5f * sinf(elapsed / 280.0f));
  uiBar(uiCy() + 28, (uiRadius() * 12) / 10, amount, UI_GREEN, UI_CYAN);
}

static void drawLifeform(uint32_t elapsed) {
  drawFrame("LA", "ANALYZER");
  uiTextCenter("GLEG", uiCy() - 4, 3, UI_RED);
  uiTextCenter("PTERO SCAN", uiCy() + 24, 1, UI_AMBER);
  const int travel = uiRadius() * 2;
  const int y = uiCy() - uiRadius() + (int)((elapsed % 2200) * travel / 2200);
  uiChord(y, UI_CYAN);
  uiTextCenter("NOCTURNAL", uiCy() + (uiRadius() * 48) / 100, 1, UI_GRID);
}

static void drawChip(uint32_t elapsed) {
  drawFrame("ICD", "INHIBITOR");
  uiGrid(10, UI_GRID);
  const float deg = (elapsed % 5000) * (360.0f / 5000.0f);
  uiSpoke(deg, 0, uiRadius() - 16, UI_CYAN);
  uiSpoke(deg + 90.0f, 0, (uiRadius() * 40) / 100, UI_AMBER);
  uiDot(uiCx(), uiCy(), 4, UI_RED);
  uiTextCenter((elapsed / 900) % 2 ? "FOREIGN" : "BODY", uiCy() + (uiRadius() * 50) / 100, 2, UI_WHITE);
}

void screenDraw(uint8_t id, uint32_t elapsedMs, uint8_t menuIndex) {
  switch (id) {
    case SCR_STANDBY:
      drawStandby(elapsedMs);
      break;
    case SCR_MENU:
      drawMenu(menuIndex);
      break;
    case SCR_DLH:
      drawDoor(elapsedMs);
      break;
    case SCR_CST:
      drawComm(elapsedMs);
      break;
    case SCR_FCC:
      drawChain(elapsedMs);
      break;
    case SCR_RSC:
      drawAxle(elapsedMs);
      break;
    case SCR_CPU:
      drawCannon(elapsedMs);
      break;
    case SCR_ET:
      drawTargets(elapsedMs);
      break;
    case SCR_EC:
      drawCharges(elapsedMs);
      break;
    case SCR_SD:
      drawSpice(elapsedMs);
      break;
    case SCR_LA:
      drawLifeform(elapsedMs);
      break;
    case SCR_ICD:
      drawChip(elapsedMs);
      break;
    default:
      drawStandby(elapsedMs);
      break;
  }
  displayGfx()->flush(true);
}
