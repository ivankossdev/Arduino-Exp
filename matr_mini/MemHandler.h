#pragma once

#include <Arduino.h>
#include <EEPROM.h>

class Memory {
public:
  static constexpr size_t kCapacity = 512;
  static constexpr size_t kMaxLength = kCapacity - 1;

  void begin();
  bool save(const char *text);
  bool pollSerial();
  const char *data() const { return buffer; }

private:
  void readString();

  char buffer[kCapacity] = {0};
  char serialLine[kMaxLength + 1] = {0};
  size_t serialLength = 0;
  bool serialOverflow = false;
  bool skipNextNewline = false;
};
