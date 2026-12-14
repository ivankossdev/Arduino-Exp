#pragma once

#include <Arduino.h>

class Memory {
public:
  static constexpr size_t kCapacity = 512;
  static constexpr size_t kMaxLength = kCapacity - 1;

  bool begin();
  bool save(const char *text);
  bool pollSerial();
  const char *data() const { return buffer; }

private:
  void load();
  bool writeMessage(const char *text, size_t length);
  bool migrateFromEeprom();

  char buffer[kCapacity] = {0};
  char serialLine[kMaxLength + 1] = {0};
  size_t serialLength = 0;
  bool serialOverflow = false;
  bool skipNextNewline = false;
  bool mounted = false;
};
