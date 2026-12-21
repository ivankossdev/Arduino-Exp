#ifndef MOVESHAPE_MSHAPE_H
#define MOVESHAPE_MSHAPE_H
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"


class MShape : private Adafruit_SSD1306 {
public:
  using Adafruit_SSD1306::Adafruit_SSD1306;
  using Adafruit_SSD1306::display;
  void init();
  void update();
  void dispCord();
  void movement(int16_t x, int16_t y);
  void clearSh();
  void drawFrame();
  int16_t getX() const;
  int16_t getY() const;
  void setPosition(int16_t x, int16_t y);  // с ограничением границ

private:
  int16_t xPos;
  int16_t yPos;
  int16_t speedX;  // скорость по X (пикселей за кадр)
  int16_t speedY;  // скорость по Y
  int16_t xOldPos;
  int16_t yOldPos;
};

#endif