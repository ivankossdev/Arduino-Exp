#include <M5Unified.h>
#include "MovableBox.h"
#include "Wall.h"
#include "Maze.h"

// 1 — выводить данные IMU, уровень и скорость в Serial (115200).
#define DEBUG_SERIAL 0

int16_t SCREEN_W;
int16_t SCREEN_H;

const uint16_t BG_COLOR = TFT_BLACK;
const uint16_t BOX_OUTLINE = TFT_GREEN;
const uint16_t BOX_FILL = TFT_CYAN;
const uint16_t WALL_COLOR = TFT_RED;
const uint16_t GOAL_COLOR = TFT_YELLOW;

const int16_t HUD_HEIGHT = 15;
const unsigned long LEVEL_CLEAR_DELAY_MS = 700;

Maze maze;
MovableBox box(0, 0, Maze::PLAYER_SIZE, Maze::PLAYER_SIZE);

M5Canvas canvas(&M5.Lcd);
bool useCanvas = false;

enum class GameState : uint8_t {
  Playing,
  LevelClear,
  Paused
};

GameState gameState = GameState::Playing;
int levelNumber = 1;
unsigned long levelClearStartedAt = 0;

unsigned long lastPhysicsMs = 0;

const unsigned long physicsInterval = 33;  // ~30 FPS для физики
const int MAX_PHYSICS_STEPS_PER_LOOP = 4;

// Управление коробкой наклоном
const float ACCEL_FILTER_ALPHA = 0.3f;   // сглаживание показаний акселерометра
const float TILT_DEADZONE_G = 0.05f;    // мёртвая зона наклона, в g (~3°)
const float TILT_TO_SPEED = 16.0f;      // px/шаг скорости на 1g наклона
const float VELOCITY_RESPONSE = 0.25f;  // скорость подстройки к цели за шаг
const float BOUNCE_FACTOR = 0.3f;
const float MAX_SPEED = 8.0f;           // px за шаг физики

float accelFilteredX = 0;
float accelFilteredY = 0;
float accelNeutralX = 0;
float accelNeutralY = 0;

float applyDeadzone(float value, float deadzone) {
  if (fabsf(value) <= deadzone) {
    return 0;
  }
  return (value > 0) ? (value - deadzone) : (value + deadzone);
}

void calibrateAccel() {
  const int samples = 64;
  const unsigned long sampleDelayMs = 5;

  float sumX = 0;
  float sumY = 0;
  int validSamples = 0;

  for (int i = 0; i < samples; ++i) {
    float ax, ay, az;
    if (M5.Imu.getAccelData(&ax, &ay, &az)) {
      sumX += ax;
      sumY += ay;
      ++validSamples;
    }
    delay(sampleDelayMs);
  }

  if (validSamples > 0) {
    accelNeutralX = sumX / validSamples;
    accelNeutralY = sumY / validSamples;
  } else {
    accelNeutralX = 0;
    accelNeutralY = 0;
  }

  // Фильтр стартует с нейтрального положения, чтобы не было рывка.
  accelFilteredX = accelNeutralX;
  accelFilteredY = accelNeutralY;

#if DEBUG_SERIAL
  Serial.printf("neutral accel = (%.3f, %.3f), valid samples = %d\n",
                accelNeutralX, accelNeutralY, validSamples);
#endif
}

void physicsStep() {
  float ax = 0;
  float ay = 0;
  float az = 0;
  const bool imuOk = M5.Imu.getAccelData(&ax, &ay, &az);

  float tiltX = 0;
  float tiltY = 0;
  float targetVx = 0;
  float targetVy = 0;

  if (imuOk) {
    // Сглаживание показаний акселерометра.
    accelFilteredX += (ax - accelFilteredX) * ACCEL_FILTER_ALPHA;
    accelFilteredY += (ay - accelFilteredY) * ACCEL_FILTER_ALPHA;

    // setRotation(3): экранная ось X направлена вдоль +Y IMU,
    // экранная ось Y — вдоль +X IMU. Считаем отклонение от нейтрали,
    // откалиброванной при запуске, поэтому коробка стоит в рабочей позе
    // и катится в сторону дополнительного наклона.
    tiltX = accelNeutralY - accelFilteredY;
    tiltY = accelNeutralX - accelFilteredX;

    tiltX = applyDeadzone(tiltX, TILT_DEADZONE_G);
    tiltY = applyDeadzone(tiltY, TILT_DEADZONE_G);

    // Целевая скорость прямо пропорциональна наклону.
    targetVx = tiltX * TILT_TO_SPEED;
    targetVy = tiltY * TILT_TO_SPEED;

    if (targetVx > MAX_SPEED) targetVx = MAX_SPEED;
    if (targetVx < -MAX_SPEED) targetVx = -MAX_SPEED;
    if (targetVy > MAX_SPEED) targetVy = MAX_SPEED;
    if (targetVy < -MAX_SPEED) targetVy = -MAX_SPEED;
  }
  // Если чтение IMU не удалось, целевая скорость остаётся нулевой:
  // коробка плавно остановится, а не поедет по устаревшим данным.

#if DEBUG_SERIAL
  Serial.printf("acc=(%.2f, %.2f, %.2f) tilt=(%.2f, %.2f) "
                "target=(%.2f, %.2f) v=(%.2f, %.2f)\n",
                ax, ay, az, tiltX, tiltY, targetVx, targetVy,
                box.vx, box.vy);
#endif

  // Плавно подводим текущую скорость к скорости, заданной наклоном.
  box.vx += (targetVx - box.vx) * VELOCITY_RESPONSE;
  box.vy += (targetVy - box.vy) * VELOCITY_RESPONSE;

  box.update();
  box.bounceEdges(SCREEN_W, SCREEN_H, maze.walls, maze.wallCount, BOUNCE_FACTOR);
}

void generateLevel() {
  const uint32_t seed = static_cast<uint32_t>(micros()) ^
                        (static_cast<uint32_t>(levelNumber) * 2654435761u);
  maze.generate(levelNumber, seed, HUD_HEIGHT);
  box.reset(maze.startX, maze.startY);

#if DEBUG_SERIAL
  Serial.printf("level %d: path %d (target %d), walls %d, seed %lu\n",
                levelNumber, maze.pathLength, maze.targetPathLength,
                maze.wallCount, static_cast<unsigned long>(seed));
#endif
}

bool goalReached() {
  return box.centerInRect(maze.goalX, maze.goalY,
                          Maze::GOAL_SIZE, Maze::GOAL_SIZE);
}

void drawGoal(LovyanGFX &lcd) {
  lcd.drawRect(maze.goalX, maze.goalY,
               Maze::GOAL_SIZE, Maze::GOAL_SIZE, GOAL_COLOR);
  lcd.drawRect(maze.goalX + 1, maze.goalY + 1,
               Maze::GOAL_SIZE - 2, Maze::GOAL_SIZE - 2, GOAL_COLOR);
}

void drawPauseOverlay(LovyanGFX &lcd) {
  const int16_t boxW = 128;
  const int16_t boxH = 38;
  const int16_t boxX = static_cast<int16_t>((SCREEN_W - boxW) / 2);
  const int16_t boxY = static_cast<int16_t>((SCREEN_H - boxH) / 2);

  lcd.fillRect(boxX, boxY, boxW, boxH, BG_COLOR);
  lcd.drawRect(boxX, boxY, boxW, boxH, TFT_WHITE);

  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, BG_COLOR);
  lcd.setCursor(boxX + 28, boxY + 5);
  lcd.print("PAUSED");

  lcd.setTextSize(1);
  lcd.setCursor(boxX + 37, boxY + 25);
  lcd.print("A: RESUME");
}

void drawScene(LovyanGFX &lcd) {
  lcd.fillScreen(BG_COLOR);

  for (int i = 0; i < maze.wallCount; ++i) {
    maze.walls[i].draw(lcd, WALL_COLOR);
  }

  drawGoal(lcd);
  box.draw(lcd, BOX_OUTLINE, BOX_FILL);

  // HUD рисуем последним, чтобы он перекрывал верхние кромки стен.
  lcd.fillRect(0, 0, SCREEN_W, HUD_HEIGHT, BG_COLOR);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, BG_COLOR);
  lcd.setCursor(2, 3);

  if (gameState == GameState::LevelClear) {
    lcd.print("LEVEL CLEAR");
  } else {
    lcd.printf("LEVEL %d", levelNumber);
  }

  if (gameState == GameState::Paused) {
    drawPauseOverlay(lcd);
  }
}

void renderFrame() {
  if (useCanvas) {
    drawScene(canvas);
    canvas.pushSprite(0, 0);
  } else {
    drawScene(M5.Lcd);
  }
}

void setup()
{
  M5.begin();
  M5.Lcd.setRotation(3);

#if DEBUG_SERIAL
  Serial.begin(115200);
#endif

  if (!M5.Imu.isEnabled()) {
    M5.Lcd.setTextSize(0);
    M5.Lcd.setTextColor(TFT_RED);
    M5.Lcd.fillScreen(BG_COLOR);
    M5.Lcd.setCursor(0, 0);
    M5.Lcd.println("Imu not found!");
    while (true) {
      M5.update();
      delay(100);
    }
  }

  SCREEN_W = M5.Lcd.width();
  SCREEN_H = M5.Lcd.height();

  // Калибровка нейтрального положения: устройство должно быть неподвижно
  // в той позе, в которой предполагается играть.
  M5.Lcd.fillScreen(BG_COLOR);
  M5.Lcd.setTextSize(1);
  M5.Lcd.setTextColor(TFT_WHITE);
  M5.Lcd.setCursor(0, 0);
  M5.Lcd.println("Tilt calibration");
  M5.Lcd.println("Keep still in working pose");
  delay(300);
  calibrateAccel();

  // Полноэкранный буфер: кадр собирается в памяти и выводится одним blit.
  canvas.setColorDepth(16);
  useCanvas = canvas.createSprite(SCREEN_W, SCREEN_H) != nullptr;
  if (!useCanvas) {
    canvas.setPsram(false);
    useCanvas = canvas.createSprite(SCREEN_W, SCREEN_H) != nullptr;
  }

#if DEBUG_SERIAL
  Serial.printf("canvas buffer: %s\n",
                useCanvas ? "ok" : "failed, using direct drawing");
#endif

  generateLevel();
  renderFrame();

  lastPhysicsMs = millis();
}

void loop() {
  M5.update();

  // Пауза доступна только в игровом состоянии. Во время LEVEL CLEAR
  // нажатие игнорируется.
  if (M5.BtnA.wasPressed()) {
    if (gameState == GameState::Playing) {
      gameState = GameState::Paused;
      renderFrame();
    } else if (gameState == GameState::Paused) {
      gameState = GameState::Playing;
      lastPhysicsMs = millis();
      renderFrame();
    }
  }

  unsigned long now = millis();

  if (gameState == GameState::Playing) {
    // Физика (30 раз в секунду) с фиксированным шагом.
    // lastPhysicsMs двигаем на interval, а не на now, чтобы не терять остаток.
    int physicsSteps = 0;
    while (now - lastPhysicsMs >= physicsInterval &&
           physicsSteps < MAX_PHYSICS_STEPS_PER_LOOP) {
      lastPhysicsMs += physicsInterval;
      ++physicsSteps;
      physicsStep();

      if (goalReached()) {
        gameState = GameState::LevelClear;
        levelClearStartedAt = millis();
        box.vx = 0;
        box.vy = 0;
        renderFrame();
        break;
      }
    }

    if (gameState == GameState::Playing) {
      // Если сильно отстали, не копим долг бесконечно.
      if (now - lastPhysicsMs >= physicsInterval) {
        lastPhysicsMs = now;
      }

      // Отрисовка только при изменении округлённой позиции.
      if (box.needsRedraw()) {
        renderFrame();
      }
    }
  } else if (gameState == GameState::LevelClear) {
    if (now - levelClearStartedAt >= LEVEL_CLEAR_DELAY_MS) {
      ++levelNumber;
      generateLevel();
      lastPhysicsMs = millis();
      gameState = GameState::Playing;
      renderFrame();
    }
  }
}
