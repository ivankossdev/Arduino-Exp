#include "mv.h"

static void swapSpeeds(int16_t& a, int16_t& b) {
  int16_t tmp = a;
  a = b;
  b = tmp;
}

// Разрешает столкновения фигур между собой, со стенами и с границами экрана.
// Повторяет проход, пока позиции не перестанут меняться (или не кончится лимит),
// чтобы цепочки из нескольких фигур не оставляли перекрытий.
static void resolveAllCollisions() {
  for (int iter = 0; iter < COLLISION_ITERATIONS; ++iter) {
    bool anyCollision = false;

    for (int i = 0; i < shapeCount; ++i) {
      for (int j = 0; j < wallCount; ++j) {
        if (checkShapeWallCollision(shapes[i], walls[j])) anyCollision = true;
      }
    }

    for (int i = 0; i < shapeCount; ++i) {
      if (constrainToWalls(shapes[i])) anyCollision = true;
    }

    for (int i = 0; i < shapeCount; ++i) {
      for (int j = i + 1; j < shapeCount; ++j) {
        if (resolveCollision(shapes[i], shapes[j])) anyCollision = true;
      }
    }

    if (!anyCollision) break;
  }

  // После последнего прохода коллизии фигур могли снова вытолкнуть фигуру
  // за пределы экрана — возвращаем её в границы.
  for (int i = 0; i < shapeCount; ++i) {
    constrainToWalls(shapes[i]);
  }
}

void Logic_1() {
  for (int i = 0; i < shapeCount; ++i) {
    shapes[i].isColliding = false;
    shapes[i].prevX = shapes[i].xPos;
    shapes[i].prevY = shapes[i].yPos;
  }

  // Сначала сдвигаем все фигуры, затем разрешаем столкновения уже
  // на новых позициях, учитывая и фигуры, и стены, и границы экрана.
  for (int i = 0; i < shapeCount; ++i) {
    shapes[i].xPos += shapes[i].speedX;
    shapes[i].yPos += shapes[i].speedY;
  }

  resolveAllCollisions();
}

bool constrainToWalls(Shape& s) {
  bool corrected = false;

  if (s.xPos < MIN_XPOS) {
    s.xPos = MIN_XPOS;
    if (s.speedX < 0) s.speedX = -s.speedX;
    corrected = true;
  }
  if (s.xPos > SCREEN_WIDTH - s.sizeShape) {
    s.xPos = SCREEN_WIDTH - s.sizeShape;
    if (s.speedX > 0) s.speedX = -s.speedX;
    corrected = true;
  }
  if (s.yPos < MIN_YPOS) {
    s.yPos = MIN_YPOS;
    if (s.speedY < 0) s.speedY = -s.speedY;
    corrected = true;
  }
  if (s.yPos > SCREEN_HEIGHT - s.sizeShape) {
    s.yPos = SCREEN_HEIGHT - s.sizeShape;
    if (s.speedY > 0) s.speedY = -s.speedY;
    corrected = true;
  }

  return corrected;
}

bool resolveCollision(Shape& a, Shape& b) {
  bool xOverlap = a.xPos < b.xPos + b.sizeShape && b.xPos < a.xPos + a.sizeShape;
  bool yOverlap = a.yPos < b.yPos + b.sizeShape && b.yPos < a.yPos + a.sizeShape;
  if (!xOverlap || !yOverlap) return false;

  a.isColliding = true;
  b.isColliding = true;

  int overlapX = min(a.xPos + a.sizeShape, b.xPos + b.sizeShape) - max(a.xPos, b.xPos);
  int overlapY = min(a.yPos + a.sizeShape, b.yPos + b.sizeShape) - max(a.yPos, b.yPos);

  if (overlapX <= overlapY) {
    int shiftA = overlapX / 2;
    int shiftB = overlapX - shiftA;

    if (a.xPos < b.xPos) {
      a.xPos -= shiftA;
      b.xPos += shiftB;
      // Обмен скоростями — упругий удар равных масс. Меняем скорости
      // только если фигуры действительно сближались, чтобы не усиливать
      // «дрожание» при повторных проходах.
      if (a.speedX > b.speedX) swapSpeeds(a.speedX, b.speedX);
    } else {
      a.xPos += shiftA;
      b.xPos -= shiftB;
      if (a.speedX < b.speedX) swapSpeeds(a.speedX, b.speedX);
    }
  } else {
    int shiftA = overlapY / 2;
    int shiftB = overlapY - shiftA;

    if (a.yPos < b.yPos) {
      a.yPos -= shiftA;
      b.yPos += shiftB;
      if (a.speedY > b.speedY) swapSpeeds(a.speedY, b.speedY);
    } else {
      a.yPos += shiftA;
      b.yPos -= shiftB;
      if (a.speedY < b.speedY) swapSpeeds(a.speedY, b.speedY);
    }
  }

  return true;
}

void drawFrame() {
  drawShape.startFrame();

  for (int i = 0; i < wallCount; ++i) {
    drawShape.drawRect(walls[i].x, walls[i].y, walls[i].w, walls[i].h, TFT_WHITE);
  }

  for (int i = 0; i < shapeCount; ++i) {
    drawShape.drawFrame(shapes[i]);
  }

  drawShape.present();
}

bool checkShapeWallCollision(Shape& s, const Wall& w) {
  bool xOverlap = s.xPos < w.x + w.w && w.x < s.xPos + s.sizeShape;
  bool yOverlap = s.yPos < w.y + w.h && w.y < s.yPos + s.sizeShape;
  if (!xOverlap || !yOverlap) return false;

  s.isColliding = true;

  int overlapX = min(s.xPos + s.sizeShape, w.x + w.w) - max(s.xPos, w.x);
  int overlapY = min(s.yPos + s.sizeShape, w.y + w.h) - max(s.yPos, w.y);

  if (overlapX < overlapY) {
    // Выталкиваем фигуру в ту сторону стены, с которой она пришла.
    if (s.xPos + s.sizeShape / 2 < w.x + w.w / 2) {
      s.xPos = w.x - s.sizeShape;
      if (s.speedX > 0) s.speedX = -s.speedX;
    } else {
      s.xPos = w.x + w.w;
      if (s.speedX < 0) s.speedX = -s.speedX;
    }
  } else {
    if (s.yPos + s.sizeShape / 2 < w.y + w.h / 2) {
      s.yPos = w.y - s.sizeShape;
      if (s.speedY > 0) s.speedY = -s.speedY;
    } else {
      s.yPos = w.y + w.h;
      if (s.speedY < 0) s.speedY = -s.speedY;
    }
  }

  return true;
}
