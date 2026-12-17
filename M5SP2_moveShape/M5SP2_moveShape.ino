#include <esp_random.h>
#include "mv.h"

DrawShape drawShape(SCREEN_WIDTH, SCREEN_HEIGHT);

Shape shapes[MAX_SHAPES] = {
  Shape(10, 30, 2, 3, 12),
  Shape(80, 60, 2, 3, 14),
  Shape(100, 100, 2, 1, 16),
  Shape(60, 120, -1, -1, 10),
};

Wall walls[MAX_WALLS] = {
  Wall(60, 16, 4, 40),
  Wall(60, SCREEN_HEIGHT - 60, 4, 40)
};

int wallCount = 2;
int shapeCount = 4;

// Контроль FPS
unsigned long previousDrawTime = 0;
const int FRAME_DELAY_MS = 1000 / 30;  // 30 FPS — идеальный баланс между плавностью и нагрузкой

bool overlapsWall(int x, int y, int size) {
  for (int i = 0; i < wallCount; ++i) {
    const Wall& w = walls[i];
    if (x < w.x + w.w && w.x < x + size && y < w.y + w.h && w.y < y + size) {
      return true;
    }
  }
  return false;
}

bool overlapsOtherShape(int x, int y, int size, int index) {
  for (int i = 0; i < shapeCount; ++i) {
    if (i == index) continue;
    const Shape& s = shapes[i];
    if (x < s.xPos + s.sizeShape && s.xPos < x + size &&
        y < s.yPos + s.sizeShape && s.yPos < y + size) {
      return true;
    }
  }
  return false;
}

void placeShapeRandomly(Shape& shape, int index) {
  const int maxX = SCREEN_WIDTH - shape.sizeShape;
  const int maxY = SCREEN_HEIGHT - shape.sizeShape;

  for (int attempt = 0; attempt < 50; ++attempt) {
    int x = random(MIN_XPOS, maxX + 1);
    int y = random(MIN_YPOS, maxY + 1);
    if (overlapsWall(x, y, shape.sizeShape)) continue;
    if (overlapsOtherShape(x, y, shape.sizeShape, index)) continue;

    shape.xPos = x;
    shape.yPos = y;
    shape.isColliding = false;
    return;
  }
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  randomSeed(esp_random());
  drawShape.begin();
}

void loop() {
  M5.update();  // Обязательно — для работы кнопок

  unsigned long currentTime = millis();

  // Обновляем логику и рисуем только с нужной частотой
  if (currentTime - previousDrawTime >= FRAME_DELAY_MS) {
    Logic_1();
    drawFrame();
    // Сохраняем фазу, чтобы не накапливать дрейф FPS; после долгой
    // паузы не устраиваем серию догоняющих кадров.
    previousDrawTime = currentTime - (currentTime - previousDrawTime) % FRAME_DELAY_MS;
  }

  // Кнопка A — перезапуск позиций
  if (M5.BtnA.wasPressed()) {
    for (int i = 0; i < shapeCount; ++i) {
      placeShapeRandomly(shapes[i], i);
    }
  }
}
