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
  this->xOldPos = 0;
  this->yOldPos = 0;

  this->xPos = 0;
  this->yPos = MIN_YPOS;

  clearDisplay();
  display();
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

