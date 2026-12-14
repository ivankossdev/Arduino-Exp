#include "MemHandler.h"
#include <LittleFS.h>
#include <EEPROM.h>

namespace {
constexpr char kMessagePath[] = "/message.txt";
constexpr char kTempPath[] = "/message.tmp";
}

bool Memory::begin() {
  memset(buffer, 0, kCapacity);
  mounted = false;
  serialLength = 0;
  serialOverflow = false;
  skipNextNewline = false;

  if (!LittleFS.begin()) {
    Serial.println("LittleFS mount failed");
    return false;
  }

  mounted = true;
  if (LittleFS.exists(kTempPath)) {
    LittleFS.remove(kTempPath);
  }
  if (!LittleFS.exists(kMessagePath)) {
    migrateFromEeprom();
  }
  load();
  return true;
}

bool Memory::save(const char *text) {
  if (text == nullptr) {
    return false;
  }
  if (!mounted) {
    Serial.println("LittleFS is not mounted");
    return false;
  }

  const size_t length = strlen(text);
  if (length > kMaxLength) {
    Serial.println("message too long");
    return false;
  }

  if (strcmp(buffer, text) == 0) {
    return true;
  }

  if (!writeMessage(text, length)) {
    return false;
  }

  memcpy(buffer, text, length);
  buffer[length] = '\0';
  if (length < kMaxLength) {
    memset(buffer + length + 1, 0, kCapacity - length - 1);
  }
  return true;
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

  if (!LittleFS.rename(kTempPath, kMessagePath)) {
    Serial.println("LittleFS rename failed");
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

void Memory::load() {
  memset(buffer, 0, kCapacity);

  File file = LittleFS.open(kMessagePath, "r");
  if (!file) {
    return;
  }

  size_t size = file.size();
  if (size > kMaxLength) {
    Serial.println("message file too long, truncated");
    size = kMaxLength;
  }

  const size_t count = file.readBytes(buffer, size);
  file.close();

  buffer[count] = '\0';
  if (count < kMaxLength) {
    memset(buffer + count + 1, 0, kCapacity - count - 1);
  }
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
        if (save(serialLine)) {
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
