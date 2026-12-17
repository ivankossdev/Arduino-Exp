#pragma once
#include <M5Unified.h>
#include "Wall.h"

class MovableBox {
public:
  float x, y;            // позиция в пикселях; float нужен для субпиксельной точности
  int16_t w, h;
  float vx, vy;
  float prevX, prevY;    // позиция до шага физики (для коллизий)
  int16_t lastDrawX, lastDrawY;  // координаты последней отрисовки (для очистки)

  MovableBox(int16_t _x, int16_t _y, int16_t _w, int16_t _h);

  void update();
  void reset(int16_t newX, int16_t newY);
  void bounceEdges(int16_t screenW, int16_t screenH, const Wall* walls, int wallCount, float bounceFactor);

  void clear(LovyanGFX &lcd, uint16_t bgColor);
  void draw(LovyanGFX &lcd, uint16_t outlineColor, uint16_t fillColor);
  bool needsRedraw() const;
  bool centerInRect(int16_t rx, int16_t ry, int16_t rw, int16_t rh) const;

private:
  void resolveScreenBounds(int16_t screenW, int16_t screenH, float bounceFactor);
  void resolveWallOverlap(const Wall& wall, int16_t screenW, int16_t screenH, float bounceFactor);
};
