#include "MemHandler.h"

void Memory::begin() {
  EEPROM.begin(kCapacity);
  readString();

  dirty = false;
  hasCommitted = false;
  lastChangeTime = millis();
  lastCommitTime = millis();
}

bool Memory::save(const char *text) {
  if (text == nullptr) {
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

  memcpy(buffer, text, length);
  buffer[length] = '\0';
  if (length < kMaxLength) {
    memset(buffer + length + 1, 0, kCapacity - length - 1);
  }

  dirty = true;
  lastChangeTime = millis();
  return true;
}

void Memory::update() {
  if (!dirty) {
    return;
  }

  const unsigned long now = millis();
  if (now - lastChangeTime < kSaveDebounceMs) {
    return;
  }
  if (hasCommitted && now - lastCommitTime < kSaveMinIntervalMs) {
    return;
  }

  const size_t length = strlen(buffer);
  for (size_t i = 0; i < length; i++) {
    EEPROM.write(i, static_cast<uint8_t>(buffer[i]));
  }
  EEPROM.write(length, 0);

  lastCommitTime = now;
  hasCommitted = true;

  if (!EEPROM.commit()) {
    Serial.println("eeprom error");
    return;
  }

  dirty = false;
  Serial.println("eeprom write");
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

void Memory::readString() {
  size_t i = 0;

  for (; i < kMaxLength; i++) {
    const char c = static_cast<char>(EEPROM.read(static_cast<int>(i)));
    if (c == '\0' || c == static_cast<char>(0xFF)) {
      break;
    }
    buffer[i] = c;
  }

  buffer[i] = '\0';
  memset(buffer + i, 0, kCapacity - i);
}
