#include "MATR.h"

namespace {
constexpr uint8_t kDataCommand = 0x40;     // автоматический инкремент адреса
constexpr uint8_t kAddressStart = 0xC0;    // адрес первого знакоместа
constexpr uint8_t kDisplayControl = 0x80;  // управление дисплеем
constexpr uint8_t kDisplayOn = 0x08;
constexpr uint8_t kHalfBitDelayUs = 1;
}

MATR::MATR(uint8_t _intensity, byte dataPin, byte clockPin)
  : intensity(_intensity > 7 ? 7 : _intensity), dataPin(dataPin), clockPin(clockPin) {
}

void MATR::begin() {
  pinMode(dataPin, OUTPUT);
  pinMode(clockPin, OUTPUT);

  digitalWrite(dataPin, HIGH);
  digitalWrite(clockPin, HIGH);
}

void MATR::start() {
  digitalWrite(clockPin, HIGH);
  digitalWrite(dataPin, HIGH);
  delayMicroseconds(kHalfBitDelayUs);
  digitalWrite(dataPin, LOW);
  delayMicroseconds(kHalfBitDelayUs);
  digitalWrite(clockPin, LOW);
}

void MATR::stop() {
  digitalWrite(clockPin, LOW);
  digitalWrite(dataPin, LOW);
  delayMicroseconds(kHalfBitDelayUs);
  digitalWrite(clockPin, HIGH);
  delayMicroseconds(kHalfBitDelayUs);
  digitalWrite(dataPin, HIGH);
  delayMicroseconds(kHalfBitDelayUs);
}

void MATR::sendCommand(byte command) {
  start();
  send(command);
  stop();
}

void MATR::send(byte data) {
  // Один байт должен уйти без вмешательства обработчиков прерываний.
  noInterrupts();
  for (int i = 0; i < 8; i++) {
    digitalWrite(clockPin, LOW);
    digitalWrite(dataPin, (data >> i) & 1 ? HIGH : LOW);
    delayMicroseconds(kHalfBitDelayUs);
    digitalWrite(clockPin, HIGH);
    delayMicroseconds(kHalfBitDelayUs);
  }
  interrupts();
}

void MATR::showDisplay() {
  sendCommand(kDataCommand);

  start();
  send(kAddressStart);
  for (uint8_t i = 0; i < 8; i++) {
    send(displayBuffer[i]);
  }
  stop();

  sendCommand(kDisplayControl | kDisplayOn | intensity);
}

void MATR::clearDisplay() {
  for (uint8_t i = 0; i < 8; i++) {
    displayBuffer[i] = 0x00;
  }
}
