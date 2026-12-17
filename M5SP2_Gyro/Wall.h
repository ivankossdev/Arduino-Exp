#pragma once
#include <M5Unified.h>

class Wall {
public:
  int16_t x, y, w, h;

  Wall() : x(0), y(0), w(0), h(0) {}

  Wall(int16_t _x, int16_t _y, int16_t _w, int16_t _h)
    : x(_x), y(_y), w(_w), h(_h) {}

  void draw(LovyanGFX &lcd, uint16_t color) const;
};
