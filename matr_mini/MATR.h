#pragma once

#include "Arduino.h"

class MATR {
public:
  MATR(uint8_t _intensity = 4, byte dataPin = D7, byte clockPin = D5);
  void begin();
  void showDisplay();
  void clearDisplay();

protected:
  byte displayBuffer[8] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  uint8_t intensity;

private:
  void sendCommand(byte cmd);
  void sendData(byte address, byte data);
  void send(byte data);
  byte dataPin;
  byte clockPin;
};
