#include "ui.h"

#include "display.h"

#include <math.h>

static Arduino_GFX *gfx() { return displayGfx(); }

void uiBegin() {
  if (gfx() == nullptr) {
    return;
  }
  gfx()->setTextWrap(false);
}

int uiCx() { return gfx()->width() / 2; }
int uiCy() { return gfx()->height() / 2; }
int uiRadius() { return min(uiCx(), uiCy()) - 8; }

void uiBackground() { gfx()->fillScreen(UI_BG); }

void uiRing(int radius, uint16_t color) { gfx()->drawCircle(uiCx(), uiCy(), radius, color); }

void uiDot(int x, int y, int radius, uint16_t color) { gfx()->fillCircle(x, y, radius, color); }

void uiTextAt(const char *text, int x, int y, uint8_t size, uint16_t color) {
  gfx()->setTextSize(size);
  gfx()->setTextColor(color);
  int16_t x1 = 0;
  int16_t y1 = 0;
  uint16_t w = 0;
  uint16_t h = 0;
  gfx()->getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  gfx()->setCursor(x - (int)w / 2 - x1, y - (int)h / 2 - y1);
  gfx()->print(text);
}

void uiTextCenter(const char *text, int y, uint8_t size, uint16_t color) {
  uiTextAt(text, uiCx(), y, size, color);
}

void uiPolar(float degFromTop, int radius, int &x, int &y) {
  const float rad = (degFromTop - 90.0f) * DEG_TO_RAD;
  x = uiCx() + (int)lroundf(cosf(rad) * radius);
  y = uiCy() + (int)lroundf(sinf(rad) * radius);
}

float uiAngleFromTop(int x, int y) {
  float deg = atan2f((float)(y - uiCy()), (float)(x - uiCx())) * RAD_TO_DEG + 90.0f;
  if (deg < 0.0f) {
    deg += 360.0f;
  }
  if (deg >= 360.0f) {
    deg -= 360.0f;
  }
  return deg;
}

void uiGrid(int lines, uint16_t color) {
  const int radius = uiRadius() - 10;
  const int radiusSq = radius * radius;
  for (int i = 1; i < lines; i++) {
    const int x = (gfx()->width() * i) / lines;
    const int y = (gfx()->height() * i) / lines;
    const int dx = x - uiCx();
    const int dy = y - uiCy();
    if ((dx * dx) < radiusSq) {
      const int half = (int)sqrtf((float)(radiusSq - dx * dx));
      gfx()->drawFastVLine(x, uiCy() - half, half * 2, color);
    }
    if ((dy * dy) < radiusSq) {
      const int half = (int)sqrtf((float)(radiusSq - dy * dy));
      gfx()->drawFastHLine(uiCx() - half, y, half * 2, color);
    }
  }
}

void uiSpoke(float degFromTop, int innerR, int outerR, uint16_t color) {
  int x0 = 0;
  int y0 = 0;
  int x1 = 0;
  int y1 = 0;
  uiPolar(degFromTop, innerR, x0, y0);
  uiPolar(degFromTop, outerR, x1, y1);
  gfx()->drawLine(x0, y0, x1, y1, color);
}

void uiFillWedge(float degCenter, float degSpan, int radius, uint16_t color) {
  int leftX = 0;
  int leftY = 0;
  int rightX = 0;
  int rightY = 0;
  uiPolar(degCenter - degSpan * 0.5f, radius, leftX, leftY);
  uiPolar(degCenter + degSpan * 0.5f, radius, rightX, rightY);
  gfx()->fillTriangle(uiCx(), uiCy(), leftX, leftY, rightX, rightY, color);
}

void uiChord(int y, uint16_t color) {
  const int radius = uiRadius() - 8;
  const int dy = y - uiCy();
  if (abs(dy) >= radius) {
    return;
  }
  const int half = (int)sqrtf((float)(radius * radius - dy * dy));
  gfx()->drawFastHLine(uiCx() - half, y, half * 2, color);
}

void uiBar(int y, int width, float amount, uint16_t fill, uint16_t frame) {
  if (amount < 0.0f) {
    amount = 0.0f;
  }
  if (amount > 1.0f) {
    amount = 1.0f;
  }
  const int x = uiCx() - width / 2;
  const int filled = (int)(width * amount);
  gfx()->drawRoundRect(x, y, width, 16, 4, frame);
  if (filled > 4) {
    gfx()->fillRoundRect(x + 2, y + 2, filled - 4, 12, 3, fill);
  }
}
