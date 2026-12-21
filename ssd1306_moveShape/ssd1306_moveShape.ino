#include "mv.h"


void setup() {
  mShape.init();
}

void loop() {
  static uint32_t lastFrameMs = 0;
  uint32_t now = millis();

  if (now - lastFrameMs >= FRAME_INTERVAL_MS) {
    lastFrameMs = now;

    mShape.update();
    mShape.drawFrame();
  }
}
