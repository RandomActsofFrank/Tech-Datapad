#pragma once

#include <Arduino.h>

constexpr uint16_t UI_BG = 0x0000;
constexpr uint16_t UI_CYAN = 0x07FF;
constexpr uint16_t UI_DIM = 0x0228;
constexpr uint16_t UI_GRID = 0x0326;
constexpr uint16_t UI_AMBER = 0xFD20;
constexpr uint16_t UI_RED = 0xF945;
constexpr uint16_t UI_GREEN = 0x07E0;
constexpr uint16_t UI_WHITE = 0xFFFF;

void uiBegin();
int uiCx();
int uiCy();
int uiRadius();
void uiBackground();
void uiRing(int radius, uint16_t color);
void uiDot(int x, int y, int radius, uint16_t color);
void uiTextAt(const char *text, int x, int y, uint8_t size, uint16_t color);
void uiTextCenter(const char *text, int y, uint8_t size, uint16_t color);
void uiPolar(float degFromTop, int radius, int &x, int &y);
float uiAngleFromTop(int x, int y);
void uiGrid(int lines, uint16_t color);
void uiSpoke(float degFromTop, int innerR, int outerR, uint16_t color);
void uiFillWedge(float degCenter, float degSpan, int radius, uint16_t color);
void uiChord(int y, uint16_t color);
void uiBar(int y, int width, float amount, uint16_t fill, uint16_t frame);
