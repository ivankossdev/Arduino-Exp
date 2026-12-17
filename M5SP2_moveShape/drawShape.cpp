#include "drawShape.h"

DrawShape::DrawShape(int w, int h) {
  width = w;
  height = h;
}

void DrawShape::begin() {
  // Портретная ориентация 135x240 — совпадает с SCREEN_WIDTH/SCREEN_HEIGHT.
  M5.Lcd.setRotation(0);
  clearScreen();
}

void DrawShape::clearScreen() {
  M5.Lcd.fillScreen(BLACK);
}

void DrawShape::show() {
  // Ничего не нужно — M5.Lcd обновляется мгновенно
}

void DrawShape::drawFrame(const Shape& s) {
  uint16_t color = s.isColliding ? TFT_RED : TFT_GREEN;
  M5.Lcd.fillRect(s.xPos, s.yPos, s.sizeShape, s.sizeShape, color);
}

void DrawShape::dispCord(const Shape& s) {
  M5.Lcd.setCursor(0, 0);
  M5.Lcd.setTextColor(WHITE, BLACK);
  M5.Lcd.printf("%4d,%4d", s.xPos, s.yPos);
}

void DrawShape::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  M5.Lcd.drawRect(x, y, w, h, color);
}
