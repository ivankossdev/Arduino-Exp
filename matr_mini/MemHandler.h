#pragma once

#include <Arduino.h>

enum class SaveResult : uint8_t {
  Ok,
  TooLong,
  RateLimited,
  IoError
};

class Memory {
public:
  static constexpr size_t kCapacity = 512;
  static constexpr size_t kMaxLength = kCapacity - 1;
  static constexpr unsigned long kMinWriteIntervalMs = 2000;

  bool begin();
  SaveResult save(const char *text);
  bool pollSerial();
  const char *data() const { return buffer; }

private:
  void load();
  bool loadFrom(const char *path);
  bool writeMessage(const char *text, size_t length);
  bool migrateFromEeprom();

  char buffer[kCapacity] = {0};
  char serialLine[kMaxLength + 1] = {0};
  size_t serialLength = 0;
  bool serialOverflow = false;
  bool skipNextNewline = false;
  bool mounted = false;
  bool hasWritten = false;
  unsigned long lastWriteTime = 0;
};
