#include <M5Unified.h>
#include "MovableBox.h"
#include "Wall.h"

int16_t SCREEN_W;
int16_t SCREEN_H;

const uint16_t BG_COLOR = TFT_BLACK;
const uint16_t BOX_OUTLINE = TFT_GREEN;
const uint16_t BOX_FILL = TFT_CYAN;
const uint16_t WALL_COLOR = TFT_RED;

MovableBox box(50, 50, 20, 20);

Wall walls[] = {
  Wall(0, 40, 80, 10),
  Wall(120, 40, 10, 40),
  // Wall(180, 20, 10, 80),
  // Wall(80, 110, 120, 10)
};
const int WALL_COUNT = sizeof(walls) / sizeof(walls[0]);

unsigned long lastPhysicsMs = 0;
unsigned long lastDrawMs = 0;

const unsigned long physicsInterval = 33;  // ~30 FPS для физики
const unsigned long drawInterval = 16;     // ~60 FPS для отрисовки
const int MAX_PHYSICS_STEPS_PER_LOOP = 4;

// Управление коробкой
const float GYRO_FILTER_ALPHA = 0.25f;  // сглаживание показаний гироскопа
const float GYRO_DEADZONE_DPS = 5.0f;   // °/с, ниже считаем покоем
const float GYRO_FACTOR = 0.0022f;      // ускорение, px/шаг² на °/с
const float FRICTION = 0.90f;
const float BOUNCE_FACTOR = 0.3f;
const float MAX_SPEED = 5.0f;           // px за шаг физики

// При FRICTION = 0.90 установившаяся скорость ≈ 0.02 * rate px/шаг:
// максимум (5 px/шаг) достигается примерно при 250 °/с.

float gyroBiasX = 0;
float gyroBiasY = 0;
float gyroFilteredX = 0;
float gyroFilteredY = 0;

void calibrateGyro() {
  const int samples = 64;
  const unsigned long sampleDelayMs = 5;

  float sumX = 0;
  float sumY = 0;

  for (int i = 0; i < samples; ++i) {
    float gx, gy, gz;
    M5.Imu.getGyroData(&gx, &gy, &gz);
    sumX += gx;
    sumY += gy;
    delay(sampleDelayMs);
  }

  gyroBiasX = sumX / samples;
  gyroBiasY = sumY / samples;
  gyroFilteredX = 0;
  gyroFilteredY = 0;
}

void physicsStep() {
  float gx, gy, gz;
  M5.Imu.getGyroData(&gx, &gy, &gz);

  // Калибровка нуля и сглаживание.
  gyroFilteredX += (gx - gyroBiasX - gyroFilteredX) * GYRO_FILTER_ALPHA;
  gyroFilteredY += (gy - gyroBiasY - gyroFilteredY) * GYRO_FILTER_ALPHA;

  float rateX = gyroFilteredX;
  float rateY = gyroFilteredY;

  if (fabsf(rateX) < GYRO_DEADZONE_DPS) rateX = 0;
  if (fabsf(rateY) < GYRO_DEADZONE_DPS) rateY = 0;

  // Считаем ускорение из гироскопа
  float ax = -rateX * GYRO_FACTOR; // изменил направление
  float ay = rateY * GYRO_FACTOR;

  // Интегрируем ускорение в скорость
  box.vx += ax;
  box.vy += ay;

  // Трение (чтобы не летал вечно)
  box.vx *= FRICTION;
  box.vy *= FRICTION;

  // Ограничение максимальной скорости
  if (box.vx > MAX_SPEED) box.vx = MAX_SPEED;
  if (box.vx < -MAX_SPEED) box.vx = -MAX_SPEED;
  if (box.vy > MAX_SPEED) box.vy = MAX_SPEED;
  if (box.vy < -MAX_SPEED) box.vy = -MAX_SPEED;

  box.update();
  box.bounceEdges(SCREEN_W, SCREEN_H, walls, WALL_COUNT, BOUNCE_FACTOR);
}

void setup() 
{
  M5.begin();
  M5.Lcd.setRotation(3);

  if (!M5.Imu.begin()) {
    M5.Lcd.setTextSize(0);
    M5.Lcd.setTextColor(TFT_RED);
    M5.Lcd.fillScreen(BG_COLOR);
    M5.Lcd.setCursor(0, 0);
    M5.Lcd.println("Imu not found!");
    while (1)
      ;
  }

  SCREEN_W = M5.Lcd.width();
  SCREEN_H = M5.Lcd.height();

  // Калибровка нуля: устройство должно быть неподвижно.
  M5.Lcd.fillScreen(BG_COLOR);
  M5.Lcd.setTextSize(1);
  M5.Lcd.setTextColor(TFT_WHITE);
  M5.Lcd.setCursor(0, 0);
  M5.Lcd.println("Gyro calibration");
  M5.Lcd.println("Keep still...");
  delay(200);
  calibrateGyro();

  M5.Lcd.fillScreen(BG_COLOR);

  for (int i = 0; i < WALL_COUNT; ++i) {
    walls[i].draw(M5.Lcd, WALL_COLOR);
  }

  box.draw(M5.Lcd, BOX_OUTLINE, BOX_FILL);

  // Serial.begin(115200);

  lastPhysicsMs = millis();
  lastDrawMs = lastPhysicsMs;

}

void loop() {
  unsigned long now = millis();

  // Физика (30 раз в секунду) с фиксированным шагом.
  // lastPhysicsMs двигаем на interval, а не на now, чтобы не терять остаток времени.
  int physicsSteps = 0;
  while (now - lastPhysicsMs >= physicsInterval &&
         physicsSteps < MAX_PHYSICS_STEPS_PER_LOOP) {
    lastPhysicsMs += physicsInterval;
    ++physicsSteps;
    physicsStep();
  }

  // Если сильно отстали (например, цикл был заблокирован), не копим долг бесконечно.
  if (now - lastPhysicsMs >= physicsInterval) {
    lastPhysicsMs = now;
  }

  // Отрисовка
  if (now - lastDrawMs >= drawInterval) {
    lastDrawMs = now;
    box.clear(M5.Lcd, BG_COLOR);
    box.draw(M5.Lcd, BOX_OUTLINE, BOX_FILL);
  }
}
