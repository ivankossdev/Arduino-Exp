#pragma once

#include <Arduino.h>
#include <EEPROM.h>

class Memory {
public:
  static constexpr size_t kCapacity = 512;
  static constexpr size_t kMaxLength = kCapacity - 1;
  // Запись в EEPROM откладывается, чтобы не изнашивать flash при частой смене текста.
  static constexpr unsigned long kSaveDebounceMs = 1000;
  static constexpr unsigned long kSaveMinIntervalMs = 10000;

  void begin();
  bool save(const char *text);
  void update();
  bool pollSerial();
  const char *data() const { return buffer; }

private:
  void readString();

  char buffer[kCapacity] = {0};
  char serialLine[kMaxLength + 1] = {0};
  size_t serialLength = 0;
  bool serialOverflow = false;
  bool skipNextNewline = false;

  bool dirty = false;
  bool hasCommitted = false;
  unsigned long lastChangeTime = 0;
  unsigned long lastCommitTime = 0;
};
