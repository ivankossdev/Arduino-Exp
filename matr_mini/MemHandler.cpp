#include "MemHandler.h"
#include <LittleFS.h>
#include <EEPROM.h>

namespace {
constexpr char kMessagePath[] = "/message.txt";
constexpr char kBackupPath[] = "/message.bak";
constexpr char kTempPath[] = "/message.tmp";
}

bool Memory::begin() {
  memset(buffer, 0, kCapacity);
  mounted = false;
  serialLength = 0;
  serialOverflow = false;
  skipNextNewline = false;
  hasWritten = false;
  lastWriteTime = 0;

  if (!LittleFS.begin()) {
    Serial.println("LittleFS mount failed");
    return false;
  }

  mounted = true;
  if (LittleFS.exists(kTempPath)) {
    LittleFS.remove(kTempPath);
  }
  if (!LittleFS.exists(kMessagePath) && !LittleFS.exists(kBackupPath)) {
    migrateFromEeprom();
  }
  load();
  return true;
}

SaveResult Memory::save(const char *text) {
  if (text == nullptr) {
    return SaveResult::IoError;
  }
  if (!mounted) {
    Serial.println("LittleFS is not mounted");
    return SaveResult::IoError;
  }

  const size_t length = strlen(text);
  if (length > kMaxLength) {
    Serial.println("message too long");
    return SaveResult::TooLong;
  }

  if (strcmp(buffer, text) == 0) {
    return SaveResult::Ok;
  }

  if (hasWritten && millis() - lastWriteTime < kMinWriteIntervalMs) {
    Serial.println("message rate limited");
    return SaveResult::RateLimited;
  }

  const bool success = writeMessage(text, length);
  lastWriteTime = millis();
  hasWritten = true;
  if (!success) {
    return SaveResult::IoError;
  }

  memcpy(buffer, text, length);
  buffer[length] = '\0';
  if (length < kMaxLength) {
    memset(buffer + length + 1, 0, kCapacity - length - 1);
  }
  return SaveResult::Ok;
}

bool Memory::writeMessage(const char *text, size_t length) {
  File file = LittleFS.open(kTempPath, "w");
  if (!file) {
    Serial.println("LittleFS open failed");
    return false;
  }

  const size_t written = file.write(reinterpret_cast<const uint8_t *>(text), length);
  file.close();

  if (written != length) {
    Serial.println("LittleFS write failed");
    LittleFS.remove(kTempPath);
    return false;
  }

  if (LittleFS.exists(kMessagePath)) {
    if (!LittleFS.rename(kMessagePath, kBackupPath)) {
      Serial.println("LittleFS backup rotate failed");
      LittleFS.remove(kTempPath);
      return false;
    }
  }

  if (!LittleFS.rename(kTempPath, kMessagePath)) {
    Serial.println("LittleFS rename failed");
    if (LittleFS.exists(kBackupPath)) {
      LittleFS.rename(kBackupPath, kMessagePath);
    }
    LittleFS.remove(kTempPath);
    return false;
  }

  return true;
}

bool Memory::migrateFromEeprom() {
  EEPROM.begin(kCapacity);

  char legacy[kCapacity];
  size_t length = 0;
  for (; length < kMaxLength; length++) {
    const char c = static_cast<char>(EEPROM.read(static_cast<int>(length)));
    if (c == '\0' || c == static_cast<char>(0xFF)) {
      break;
    }
    legacy[length] = c;
  }

  if (length == 0) {
    EEPROM.end();
    return false;
  }

  legacy[length] = '\0';
  if (!writeMessage(legacy, length)) {
    Serial.println("EEPROM migration failed");
    EEPROM.end();
    return false;
  }

  EEPROM.write(0, 0);
  EEPROM.commit();
  EEPROM.end();
  Serial.println("message migrated from EEPROM");
  return true;
}

bool Memory::loadFrom(const char *path) {
  File file = LittleFS.open(path, "r");
  if (!file) {
    return false;
  }

  const size_t size = file.size();
  if (size > kMaxLength) {
    file.close();
    return false;
  }

  const size_t count = file.readBytes(buffer, size);
  file.close();
  if (count != size) {
    return false;
  }

  buffer[count] = '\0';
  if (count < kMaxLength) {
    memset(buffer + count + 1, 0, kCapacity - count - 1);
  }
  return true;
}

void Memory::load() {
  memset(buffer, 0, kCapacity);

  if (loadFrom(kMessagePath)) {
    return;
  }

  if (LittleFS.exists(kMessagePath)) {
    Serial.println("message main file invalid, removed");
    LittleFS.remove(kMessagePath);
  }

  if (loadFrom(kBackupPath)) {
    Serial.println("message restored from backup");
    return;
  }

  memset(buffer, 0, kCapacity);
}

bool Memory::pollSerial() {
  bool saved = false;

  while (Serial.available() > 0) {
    const int raw = Serial.read();
    if (raw < 0) {
      break;
    }
    const char c = static_cast<char>(raw);

    if (c == '\r' || c == '\n') {
      if (c == '\n' && skipNextNewline) {
        skipNextNewline = false;
        continue;
      }
      skipNextNewline = (c == '\r');

      if (serialOverflow) {
        Serial.println("serial message too long");
      } else {
        serialLine[serialLength] = '\0';
        if (save(serialLine) == SaveResult::Ok) {
          saved = true;
        }
      }

      serialLength = 0;
      serialOverflow = false;
      continue;
    }

    skipNextNewline = false;

    if (serialLength < kMaxLength) {
      serialLine[serialLength++] = c;
    } else {
      serialOverflow = true;
    }
  }

  return saved;
}
