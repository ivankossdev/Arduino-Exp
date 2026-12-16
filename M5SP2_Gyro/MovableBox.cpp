#include "MovableBox.h"
#include <cmath>

MovableBox::MovableBox(int16_t _x, int16_t _y, int16_t _w, int16_t _h)
  : x(_x), y(_y), w(_w), h(_h), vx(0), vy(0), prevX(_x), prevY(_y) {
}

void MovableBox::update() {
  prevX = x;
  prevY = y;

  x += vx;
  y += vy;
}

static bool rectIntersect(float x1, float y1, float w1, float h1,
                          float x2, float y2, float w2, float h2) {
  return !(x1 + w1 <= x2 || x2 + w2 <= x1 ||
           y1 + h1 <= y2 || y2 + h2 <= y1);
}

static int16_t toPixel(float value) {
  return static_cast<int16_t>(lroundf(value));
}

void MovableBox::bounceEdges(int16_t screenW, int16_t screenH,
                             const Wall* walls, int wallCount,
                             float bounceFactor) {
  // Стены обрабатываем до границ экрана: prevX/prevY — реальная позиция до
  // шага физики, и она ещё не изменена отскоком от края экрана.
  for (int i = 0; i < wallCount; ++i) {
    const Wall& wall = walls[i];
    if (!rectIntersect(x, y, w, h, wall.x, wall.y, wall.w, wall.h)) {
      continue;
    }

    bool hitLeft = (prevX + w <= wall.x) && (x + w > wall.x);
    bool hitRight = (prevX >= wall.x + wall.w) && (x < wall.x + wall.w);
    bool hitTop = (prevY + h <= wall.y) && (y + h > wall.y);
    bool hitBottom = (prevY >= wall.y + wall.h) && (y < wall.y + wall.h);

    if (!hitLeft && !hitRight && !hitTop && !hitBottom) {
      // Коробка уже перекрывает стену (не пересекала её за этот шаг).
      // Выталкиваем по минимальному перекрытию.
      const float depthLeft = (x + w) - wall.x;
      const float depthRight = (wall.x + wall.w) - x;
      const float depthTop = (y + h) - wall.y;
      const float depthBottom = (wall.y + wall.h) - y;

      if (depthLeft <= depthRight) {
        hitLeft = true;
      } else {
        hitRight = true;
      }
      if (depthTop <= depthBottom) {
        hitTop = true;
      } else {
        hitBottom = true;
      }
    }

    bool hitX = hitLeft || hitRight;
    bool hitY = hitTop || hitBottom;

    // Если за один шаг коробка пересекла обе оси — выбираем более «мелкое»
    // проникновение (сторона входа уже известна из prevX/prevY).
    if (hitX && hitY) {
      const float depthX = hitLeft ? (x + w) - wall.x : (wall.x + wall.w) - x;
      const float depthY = hitTop ? (y + h) - wall.y : (wall.y + wall.h) - y;
      if (depthX <= depthY) {
        hitY = false;
      } else {
        hitX = false;
      }
    }

    if (hitX) {
      if (hitLeft) {
        x = wall.x - w;
        if (vx > 0) vx = -vx * bounceFactor;
      } else {
        x = wall.x + wall.w;
        if (vx < 0) vx = -vx * bounceFactor;
      }
    }

    if (hitY) {
      if (hitTop) {
        y = wall.y - h;
        if (vy > 0) vy = -vy * bounceFactor;
      } else {
        y = wall.y + wall.h;
        if (vy < 0) vy = -vy * bounceFactor;
      }
    }
  }

  // Отскок от границ экрана
  if (x < 0) {
    x = 0;
    if (vx < 0) vx = -vx * bounceFactor;
  }
  if (x + w > screenW) {
    x = screenW - w;
    if (vx > 0) vx = -vx * bounceFactor;
  }
  if (y < 0) {
    y = 0;
    if (vy < 0) vy = -vy * bounceFactor;
  }
  if (y + h > screenH) {
    y = screenH - h;
    if (vy > 0) vy = -vy * bounceFactor;
  }
}

void MovableBox::clear(M5GFX &lcd, uint16_t bgColor) {
  const int16_t px = toPixel(prevX);
  const int16_t py = toPixel(prevY);

  lcd.drawRect(px, py, w, h, bgColor);
  lcd.fillRect(px + 1, py + 1, w - 2, h - 2, bgColor);
}

void MovableBox::draw(M5GFX &lcd, uint16_t outlineColor, uint16_t fillColor) {
  const int16_t px = toPixel(x);
  const int16_t py = toPixel(y);

  lcd.drawRect(px, py, w, h, outlineColor);
  lcd.fillRect(px + 1, py + 1, w - 2, h - 2, fillColor);
}
