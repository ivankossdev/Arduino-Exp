#include "mv.h"

int16_t targetX = -1;
int16_t targetY = -1;

MShape mShape(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void mvCord(int16_t x, int16_t y) {
  mShape.setPosition(x, y);

  mShape.movement(mShape.getX(), mShape.getY());
  mShape.dispCord();
  mShape.display();
}


// Ручное движение: один вызов — один шаг (1 пиксель).
// Для непрерывного движения вызывайте функцию в loop().
void mvDown() {
  if (mShape.getY() < MAX_YPOS) {
    mvCord(mShape.getX(), mShape.getY() + 1);
  }
}


void mvLeft() {
  if (mShape.getX() > MIN_XPOS) {
    mvCord(mShape.getX() - 1, mShape.getY());
  }
}


void mvUp() {
  if (mShape.getY() > MIN_YPOS) {
    mvCord(mShape.getX(), mShape.getY() - 1);
  }
}


void downAndRight() {
  if (mShape.getY() < MAX_YPOS && mShape.getX() < MAX_XPOS) {
    mvCord(mShape.getX() + 1, mShape.getY() + 1);
  }
}


void upAndRight() {
  if (mShape.getY() > MIN_YPOS && mShape.getX() < MAX_XPOS) {
    mvCord(mShape.getX() + 1, mShape.getY() - 1);
  }
}


void downAndLeft() {
  if (mShape.getY() < MAX_YPOS && mShape.getX() > MIN_XPOS) {
    mvCord(mShape.getX() - 1, mShape.getY() + 1);
  }
}


void upAndLeft() {
  if (mShape.getY() > MIN_YPOS && mShape.getX() > MIN_XPOS) {
    mvCord(mShape.getX() - 1, mShape.getY() - 1);
  }
}


void stepTowardsTarget() {
  if (targetX == -1 || targetY == -1) {
    return; 
  }

  // Цель за пределами экрана — приводим к допустимым границам,
  // иначе фигура никогда с ней не сравняется и цель не сбросится.
  targetX = constrain(targetX, MIN_XPOS, MAX_XPOS);
  targetY = constrain(targetY, MIN_YPOS, MAX_YPOS);

  int16_t x = mShape.getX();
  int16_t y = mShape.getY();

  // X
  if (x < targetX) {
    int dist = targetX - x;
    if (dist <= STEP_SIZE) {
      x = targetX;      // если осталось меньше шага — ставим ровно
    } else {
      x += STEP_SIZE;  // иначе обычный шаг
    }
  } else if (x > targetX) {
    int dist = x - targetX;
    if (dist <= STEP_SIZE) {
      x = targetX;
    } else {
      x -= STEP_SIZE;
    }
  }

  // Y
  if (y < targetY) {
    int dist = targetY - y;
    if (dist <= STEP_SIZE) {
      y = targetY;
    } else {
      y += STEP_SIZE;
    }
  } else if (y > targetY) {
    int dist = y - targetY;
    if (dist <= STEP_SIZE) {
      y = targetY;
    } else {
      y -= STEP_SIZE;
    }
  }

  mShape.setPosition(x, y);

  if (mShape.getX() == targetX && mShape.getY() == targetY) {
    targetX = -1;
    targetY = -1;
  }
}
