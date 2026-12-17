#include "drawShape.h"

DrawShape::DrawShape(int w, int h) : canvas(&M5.Lcd) {
  width = w;
  height = h;
}

void DrawShape::begin() {
  // Портретная ориентация 135x240 — совпадает с SCREEN_WIDTH/SCREEN_HEIGHT.
  M5.Lcd.setRotation(0);

  // Полноэкранный буфер: кадр собирается в памяти и выводится одним blit.
  canvas.setColorDepth(16);
  useCanvas = canvas.createSprite(width, height) != nullptr;
  if (!useCanvas) {
    canvas.setPsram(false);
    useCanvas = canvas.createSprite(width, height) != nullptr;
  }

  M5.Lcd.fillScreen(BLACK);
}

LovyanGFX& DrawShape::surface() {
  if (useCanvas) return canvas;
  return M5.Lcd;
}

void DrawShape::clearScreen() {
  surface().fillScreen(BLACK);
}

void DrawShape::startFrame() {
  clearScreen();
}

void DrawShape::present() {
  if (useCanvas) canvas.pushSprite(0, 0);
}

void DrawShape::drawFrame(const Shape& s) {
  uint16_t color = s.isColliding ? TFT_RED : TFT_GREEN;
  surface().fillRect(s.xPos, s.yPos, s.sizeShape, s.sizeShape, color);
}

void DrawShape::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  surface().fillRect(x, y, w, h, color);
}
