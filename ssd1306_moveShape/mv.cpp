#include "mv.h"

int16_t targetX = -1;
int16_t targetY = -1;

MShape mShape(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void mshInit() {
  mShape.init();
}


void mvCord(int16_t x, int16_t y) {
  
  mShape.xPos = x;
  mShape.yPos = y;

  if (mShape.xPos > MAX_XPOS) mShape.xPos = MAX_XPOS;
  if (mShape.xPos < MIN_XPOS) mShape.xPos = MIN_XPOS;
  if (mShape.yPos > MAX_YPOS) mShape.yPos = MAX_YPOS;
  if (mShape.yPos < MIN_YPOS) mShape.yPos = MIN_YPOS;

  // Для ручного движения можно рисовать сразу, но аккуратно
  mShape.movement(mShape.xPos, mShape.yPos);
  mShape.dispCord();
  mShape.updateDisplay();
}


// Ручное движение: один вызов — один шаг (1 пиксель).
// Для непрерывного движения вызывайте функцию в loop().
void mvDown() {
  if (mShape.yPos < MAX_YPOS) {
    mvCord(mShape.xPos, mShape.yPos + 1);
  }
}


void mvLeft() {
  if (mShape.xPos > MIN_XPOS) {
    mvCord(mShape.xPos - 1, mShape.yPos);
  }
}


void mvUp() {
  if (mShape.yPos > MIN_YPOS) {
    mvCord(mShape.xPos, mShape.yPos - 1);
  }
}


void downAndRight() {
  if (mShape.yPos < MAX_YPOS && mShape.xPos < MAX_XPOS) {
    mvCord(mShape.xPos + 1, mShape.yPos + 1);
  }
}


void upAndRight() {  // исправлено имя
  if (mShape.yPos > MIN_YPOS && mShape.xPos < MAX_XPOS) {
    mvCord(mShape.xPos + 1, mShape.yPos - 1);
  }
}


void downAndLeft() {
  if (mShape.yPos < MAX_YPOS && mShape.xPos > MIN_XPOS) {
    mvCord(mShape.xPos - 1, mShape.yPos + 1);
  }
}


void upAndLeft() {
  if (mShape.yPos > MIN_YPOS && mShape.xPos > MIN_XPOS) {
    mvCord(mShape.xPos - 1, mShape.yPos - 1);
  }
}


void stepTowardsTarget() {
  if (targetX == -1 || targetY == -1) {
    return; 
  }

  // Цель за пределами экрана — приводим к допустимым границам,
  // иначе xPos/yPos никогда с ней не сравняются и цель не сбросится.
  targetX = constrain(targetX, MIN_XPOS, MAX_XPOS);
  targetY = constrain(targetY, MIN_YPOS, MAX_YPOS);

  // X
  if (mShape.xPos < targetX) {
    int dist = targetX - mShape.xPos;
    if (dist <= STEP_SIZE) {
      mShape.xPos = targetX;      // если осталось меньше шага — ставим ровно
    } else {
      mShape.xPos += STEP_SIZE;  // иначе обычный шаг
    }
  } else if (mShape.xPos > targetX) {
    int dist = mShape.xPos - targetX;
    if (dist <= STEP_SIZE) {
      mShape.xPos = targetX;
    } else {
      mShape.xPos -= STEP_SIZE;
    }
  }

  // Y
  if (mShape.yPos < targetY) {
    int dist = targetY - mShape.yPos;
    if (dist <= STEP_SIZE) {
      mShape.yPos = targetY;
    } else {
      mShape.yPos += STEP_SIZE;
    }
  } else if (mShape.yPos > targetY) {
    int dist = mShape.yPos - targetY;
    if (dist <= STEP_SIZE) {
      mShape.yPos = targetY;
    } else {
      mShape.yPos -= STEP_SIZE;
    }
  }

  mShape.xPos = constrain(mShape.xPos, MIN_XPOS, MAX_XPOS);
  mShape.yPos = constrain(mShape.yPos, MIN_YPOS, MAX_YPOS);

  if (mShape.xPos == targetX && mShape.yPos == targetY) {
    targetX = -1;
    targetY = -1;
  }
}





