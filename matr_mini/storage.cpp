#include "storage.h"
#include <LittleFS.h>

namespace {
constexpr unsigned long kFormatWaitMs = 15000;
constexpr size_t kCommandMaxLength = 16;
}

bool storageBegin() {
  LittleFSConfig fsConfig;
  fsConfig.setAutoFormat(false);
  if (!LittleFS.setConfig(fsConfig)) {
    Serial.println("LittleFS config failed");
  }

  if (LittleFS.begin()) {
    return true;
  }

  Serial.println("LittleFS mount failed: filesystem is not formatted or damaged.");
  Serial.println("Send 'format' and press Enter within 15 seconds to format it.");
  Serial.println("All LittleFS files will be erased.");

  const unsigned long started = millis();
  String command;
  while (millis() - started < kFormatWaitMs) {
    while (Serial.available() > 0) {
      const char c = static_cast<char>(Serial.read());
      if (c == '\r' || c == '\n') {
        command.trim();
        command.toLowerCase();
        if (command == "format") {
          Serial.println("Formatting LittleFS...");
          if (!LittleFS.format()) {
            Serial.println("LittleFS format failed");
            return false;
          }
          if (!LittleFS.begin()) {
            Serial.println("LittleFS mount after format failed");
            return false;
          }
          Serial.println("LittleFS formatted and mounted");
          return true;
        }
        command = String();
      } else if (command.length() < kCommandMaxLength) {
        command += c;
      }
    }
    delay(10);
  }

  Serial.println("LittleFS not formatted; storage is unavailable.");
  return false;
}
