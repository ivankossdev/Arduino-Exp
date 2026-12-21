#include "mShape.h"


void MShape::init() {
  Serial.begin(115200);

  speedX = 1;
  speedY = 1;

  Wire.begin(OLED_SDA, OLED_SCL);

  if (!begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed, restarting..."));
    delay(1000);
    ESP.restart();
  }
  this->xPos = MIN_XPOS;
  this->yPos = MIN_YPOS;

  this->xOldPos = xPos;
  this->yOldPos = yPos;

  clearDisplay();
  drawRect(0, YELLOW_ZONE_HEIGHT, SCREEN_WIDTH,
           SCREEN_HEIGHT - YELLOW_ZONE_HEIGHT, WHITE);
  display();
}


void MShape::update() {
  xPos += speedX;
  yPos += speedY;

  // Отскок по X + выталкивание на границу
  if (xPos <= MIN_XPOS) {
    xPos = MIN_XPOS;
    speedX = -speedX;
  } else if (xPos >= MAX_XPOS) {
    xPos = MAX_XPOS;
    speedX = -speedX;
  }

  // Отскок по Y + выталкивание на границу (с учётом жёлтой зоны и рамки)
  if (yPos <= MIN_YPOS) {
    yPos = MIN_YPOS;
    speedY = -speedY;
  } else if (yPos >= MAX_YPOS) {
    yPos = MAX_YPOS;
    speedY = -speedY;
  }
}


int16_t MShape::getX() const {
  return xPos;
}


int16_t MShape::getY() const {
  return yPos;
}


void MShape::setPosition(int16_t x, int16_t y) {
  xPos = constrain(x, MIN_XPOS, MAX_XPOS);
  yPos = constrain(y, MIN_YPOS, MAX_YPOS);
}


void MShape::dispCord() {
  fillRect(0, 0, SCREEN_WIDTH, YELLOW_ZONE_HEIGHT, BLACK);

  setTextSize(1);
  setTextColor(SSD1306_WHITE);
  setCursor(0, 0);

  char buf[32];
  snprintf(buf, sizeof(buf), "Pos: X%d Y%d", xPos, yPos);
  print(buf);
}


void MShape::movement(int16_t x, int16_t y) {
  xPos = x;
  yPos = y;

  clearSh();
  fillRect(x, y, SIZE_SHAPE, SIZE_SHAPE, WHITE);
}


void MShape::clearSh() {
  fillRect(xOldPos, yOldPos, SIZE_SHAPE, SIZE_SHAPE, BLACK);
  xOldPos = xPos;
  yOldPos = yPos;
}


void MShape::drawFrame() {

  fillRect(xOldPos, yOldPos, SIZE_SHAPE, SIZE_SHAPE, BLACK);
  xOldPos = xPos;
  yOldPos = yPos;

  fillRect(xPos, yPos, SIZE_SHAPE, SIZE_SHAPE, WHITE);

  dispCord();
  display();
}

