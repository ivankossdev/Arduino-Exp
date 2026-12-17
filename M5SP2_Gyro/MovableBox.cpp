#include "MovableBox.h"
#include <cmath>

MovableBox::MovableBox(int16_t _x, int16_t _y, int16_t _w, int16_t _h)
  : x(_x), y(_y), w(_w), h(_h), vx(0), vy(0), prevX(_x), prevY(_y),
    lastDrawX(_x), lastDrawY(_y) {
}

void MovableBox::update() {
  prevX = x;
  prevY = y;

  x += vx;
  y += vy;
}

void MovableBox::reset(int16_t newX, int16_t newY) {
  x = newX;
  y = newY;
  vx = 0;
  vy = 0;
  prevX = x;
  prevY = y;
  lastDrawX = newX;
  lastDrawY = newY;
}

static bool rectIntersect(float x1, float y1, float w1, float h1,
                          float x2, float y2, float w2, float h2) {
  return !(x1 + w1 <= x2 || x2 + w2 <= x1 ||
           y1 + h1 <= y2 || y2 + h2 <= y1);
}

static int16_t toPixel(float value) {
  return static_cast<int16_t>(lroundf(value));
}

bool MovableBox::needsRedraw() const {
  return toPixel(x) != lastDrawX || toPixel(y) != lastDrawY;
}

bool MovableBox::centerInRect(int16_t rx, int16_t ry, int16_t rw, int16_t rh) const {
  const float cx = x + w * 0.5f;
  const float cy = y + h * 0.5f;
  return cx >= rx && cx <= rx + rw && cy >= ry && cy <= ry + rh;
}

void MovableBox::resolveScreenBounds(int16_t screenW, int16_t screenH,
                                     float bounceFactor) {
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

void MovableBox::resolveWallOverlap(const Wall& wall, int16_t screenW,
                                    int16_t screenH, float bounceFactor) {
  enum Side { SIDE_LEFT, SIDE_RIGHT, SIDE_TOP, SIDE_BOTTOM };

  bool found = false;
  float bestDistance = 0.0f;
  Side bestSide = SIDE_LEFT;

  float distance = (x + w) - wall.x;
  if (wall.x - w >= 0) {
    found = true;
    bestDistance = distance;
    bestSide = SIDE_LEFT;
  }

  distance = (wall.x + wall.w) - x;
  if (wall.x + wall.w + w <= screenW && (!found || distance < bestDistance)) {
    found = true;
    bestDistance = distance;
    bestSide = SIDE_RIGHT;
  }

  distance = (y + h) - wall.y;
  if (wall.y - h >= 0 && (!found || distance < bestDistance)) {
    found = true;
    bestDistance = distance;
    bestSide = SIDE_TOP;
  }

  distance = (wall.y + wall.h) - y;
  if (wall.y + wall.h + h <= screenH && (!found || distance < bestDistance)) {
    found = true;
    bestDistance = distance;
    bestSide = SIDE_BOTTOM;
  }

  if (!found) {
    // Стороны, остающейся внутри экрана, нет — берём минимальный выход.
    bestDistance = (x + w) - wall.x;
    bestSide = SIDE_LEFT;

    distance = (wall.x + wall.w) - x;
    if (distance < bestDistance) {
      bestDistance = distance;
      bestSide = SIDE_RIGHT;
    }

    distance = (y + h) - wall.y;
    if (distance < bestDistance) {
      bestDistance = distance;
      bestSide = SIDE_TOP;
    }

    distance = (wall.y + wall.h) - y;
    if (distance < bestDistance) {
      bestDistance = distance;
      bestSide = SIDE_BOTTOM;
    }
  }

  switch (bestSide) {
    case SIDE_LEFT:
      x = wall.x - w;
      if (vx > 0) vx = -vx * bounceFactor;
      break;
    case SIDE_RIGHT:
      x = wall.x + wall.w;
      if (vx < 0) vx = -vx * bounceFactor;
      break;
    case SIDE_TOP:
      y = wall.y - h;
      if (vy > 0) vy = -vy * bounceFactor;
      break;
    case SIDE_BOTTOM:
      y = wall.y + wall.h;
      if (vy < 0) vy = -vy * bounceFactor;
      break;
  }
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
      resolveWallOverlap(wall, screenW, screenH, bounceFactor);
      continue;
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
  resolveScreenBounds(screenW, screenH, bounceFactor);

  // Прижатие к экрану могло снова завести коробку в стену — проверяем
  // перекрытия повторно и выбираем сторону, остающуюся внутри экрана.
  for (int pass = 0; pass < 3; ++pass) {
    bool overlapped = false;
    for (int i = 0; i < wallCount; ++i) {
      const Wall& wall = walls[i];
      if (!rectIntersect(x, y, w, h, wall.x, wall.y, wall.w, wall.h)) {
        continue;
      }
      resolveWallOverlap(wall, screenW, screenH, bounceFactor);
      overlapped = true;
    }
    if (!overlapped) {
      break;
    }
  }
}

void MovableBox::clear(LovyanGFX &lcd, uint16_t bgColor) {
  lcd.fillRect(lastDrawX, lastDrawY, w, h, bgColor);
}

void MovableBox::draw(LovyanGFX &lcd, uint16_t outlineColor, uint16_t fillColor) {
  const int16_t px = toPixel(x);
  const int16_t py = toPixel(y);

  lcd.drawRect(px, py, w, h, outlineColor);
  lcd.fillRect(px + 1, py + 1, w - 2, h - 2, fillColor);

  lastDrawX = px;
  lastDrawY = py;
}
