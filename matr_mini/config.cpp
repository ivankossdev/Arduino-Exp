#include "config.h"
#include <LittleFS.h>
#include <IPAddress.h>

namespace {
constexpr char kConfigPath[] = "/config.txt";
constexpr char kConfigBackupPath[] = "/config.bak";
constexpr char kConfigTempPath[] = "/config.tmp";
constexpr size_t kPasswordLength = 12;
constexpr char kPasswordAlphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789";

void generatePassword(char *out, size_t length) {
  const size_t alphabetSize = sizeof(kPasswordAlphabet) - 1;
  for (size_t i = 0; i < length; i++) {
    out[i] = kPasswordAlphabet[ESP.random() % alphabetSize];
  }
  out[length] = '\0';
}
}

bool Config::begin() {
  mounted = LittleFS.begin();
  if (!mounted) {
    Serial.println("LittleFS mount failed (config)");
    defaults(values);
    return false;
  }

  if (LittleFS.exists(kConfigTempPath)) {
    LittleFS.remove(kConfigTempPath);
  }

  defaults(values);

  if (LittleFS.exists(kConfigPath)) {
    if (!loadFile(values, kConfigPath)) {
      if (LittleFS.exists(kConfigPath)) {
        LittleFS.remove(kConfigPath);
      }
      if (!writeFile(values)) {
        Serial.println("config repair failed");
        return false;
      }
      Serial.println("config repaired");
    }
  } else {
    const bool hasBackup = LittleFS.exists(kConfigBackupPath);
    const bool restored = hasBackup && loadFile(values, kConfigBackupPath);
    if (!writeFile(values)) {
      Serial.println("config create failed");
      return false;
    }
    if (restored) {
      Serial.println("config restored from backup");
    } else if (hasBackup) {
      Serial.println("config partially restored from backup");
    } else {
      Serial.println("config created");
    }
  }

  return true;
}

bool Config::apply(const String &ssid,
                   const String &apPassword,
                   const String &adminPassword,
                   const String &otaPassword,
                   const String &hostname,
                   const String &ip,
                   const String &gateway,
                   const String &subnet,
                   String &error) {
  error = String();

  if (!mounted) {
    error = "LittleFS недоступна";
    return false;
  }

  Values candidate = values;

  if (ssid.length() > 0) {
    if (!validSsid(ssid)) {
      error = "SSID: 1–32 байта, без управляющих символов";
      return false;
    }
    copy(candidate.ssid, sizeof(candidate.ssid), ssid);
  }

  if (apPassword.length() > 0) {
    if (!validPassword(apPassword)) {
      error = "Пароль Wi-Fi: 8–63 печатных ASCII-символа без пробелов";
      return false;
    }
    copy(candidate.apPassword, sizeof(candidate.apPassword), apPassword);
  }

  if (adminPassword.length() > 0) {
    if (!validPassword(adminPassword)) {
      error = "Пароль администратора: 8–63 печатных ASCII-символа без пробелов";
      return false;
    }
    copy(candidate.adminPassword, sizeof(candidate.adminPassword), adminPassword);
  }

  if (otaPassword.length() > 0) {
    if (!validPassword(otaPassword)) {
      error = "Пароль OTA: 8–63 печатных ASCII-символа без пробелов";
      return false;
    }
    copy(candidate.otaPassword, sizeof(candidate.otaPassword), otaPassword);
  }

  if (hostname.length() > 0) {
    if (!validHostname(hostname)) {
      error = "Имя хоста: 1–32 буквы, цифры или дефис, без дефиса в начале и конце";
      return false;
    }
    copy(candidate.hostname, sizeof(candidate.hostname), hostname);
  }

  if (ip.length() > 0) {
    if (!validIPv4(ip)) {
      error = "Некорректный IP-адрес";
      return false;
    }
    copy(candidate.ip, sizeof(candidate.ip), ip);
  }

  if (gateway.length() > 0) {
    if (!validIPv4(gateway)) {
      error = "Некорректный шлюз";
      return false;
    }
    copy(candidate.gateway, sizeof(candidate.gateway), gateway);
  }

  if (subnet.length() > 0) {
    if (!validIPv4(subnet)) {
      error = "Некорректная маска подсети";
      return false;
    }
    copy(candidate.subnet, sizeof(candidate.subnet), subnet);
  }

  if (memcmp(&candidate, &values, sizeof(Values)) == 0) {
    return true;
  }

  if (!writeFile(candidate)) {
    error = "не удалось записать /config.txt";
    return false;
  }

  values = candidate;
  return true;
}

void Config::defaults(Values &v) {
  const unsigned long chip = static_cast<unsigned long>(ESP.getChipId() & 0xFFFFFFu);

  snprintf(v.ssid, sizeof(v.ssid), "MATR-%06lX", chip);
  snprintf(v.hostname, sizeof(v.hostname), "matr-%06lx", chip);
  generatePassword(v.apPassword, kPasswordLength);
  generatePassword(v.adminPassword, kPasswordLength);
  if (strcmp(v.apPassword, v.adminPassword) == 0) {
    generatePassword(v.adminPassword, kPasswordLength);
  }
  for (int attempt = 0; attempt < 5; attempt++) {
    generatePassword(v.otaPassword, kPasswordLength);
    if (strcmp(v.otaPassword, v.apPassword) != 0 &&
        strcmp(v.otaPassword, v.adminPassword) != 0) {
      break;
    }
  }
  snprintf(v.ip, sizeof(v.ip), "192.168.0.100");
  snprintf(v.gateway, sizeof(v.gateway), "192.168.0.100");
  snprintf(v.subnet, sizeof(v.subnet), "255.255.255.0");
}

bool Config::loadFile(Values &v, const char *path) {
  File file = LittleFS.open(path, "r");
  if (!file) {
    return false;
  }

  String content = file.readString();
  file.close();

  bool seenSsid = false;
  bool seenApPassword = false;
  bool seenAdminPassword = false;
  bool seenOtaPassword = false;
  bool seenHostname = false;
  bool seenIp = false;
  bool seenGateway = false;
  bool seenSubnet = false;

  int start = 0;
  while (start < static_cast<int>(content.length())) {
    int end = content.indexOf('\n', start);
    if (end < 0) {
      end = content.length();
    }

    String line = content.substring(start, end);
    start = end + 1;

    if (line.length() > 0 && line.charAt(line.length() - 1) == '\r') {
      line.remove(line.length() - 1);
    }
    if (line.length() == 0) {
      continue;
    }

    const int separator = line.indexOf('=');
    if (separator <= 0) {
      continue;
    }

    const String key = line.substring(0, separator);
    const String value = line.substring(separator + 1);

    if (key == "ssid") {
      if (validSsid(value)) {
        copy(v.ssid, sizeof(v.ssid), value);
        seenSsid = true;
      }
    } else if (key == "ap_pass") {
      if (validPassword(value)) {
        copy(v.apPassword, sizeof(v.apPassword), value);
        seenApPassword = true;
      }
    } else if (key == "admin_pass") {
      if (validPassword(value)) {
        copy(v.adminPassword, sizeof(v.adminPassword), value);
        seenAdminPassword = true;
      }
    } else if (key == "ota_pass") {
      if (validPassword(value)) {
        copy(v.otaPassword, sizeof(v.otaPassword), value);
        seenOtaPassword = true;
      }
    } else if (key == "hostname") {
      if (validHostname(value)) {
        copy(v.hostname, sizeof(v.hostname), value);
        seenHostname = true;
      }
    } else if (key == "ip") {
      if (validIPv4(value)) {
        copy(v.ip, sizeof(v.ip), value);
        seenIp = true;
      }
    } else if (key == "gateway") {
      if (validIPv4(value)) {
        copy(v.gateway, sizeof(v.gateway), value);
        seenGateway = true;
      }
    } else if (key == "subnet") {
      if (validIPv4(value)) {
        copy(v.subnet, sizeof(v.subnet), value);
        seenSubnet = true;
      }
    }
  }

  return seenSsid && seenApPassword && seenAdminPassword && seenOtaPassword &&
         seenHostname && seenIp && seenGateway && seenSubnet;
}

bool Config::writeFile(const Values &v) {
  String content;
  content.reserve(320);
  content += "ssid=";
  content += v.ssid;
  content += '\n';
  content += "ap_pass=";
  content += v.apPassword;
  content += '\n';
  content += "admin_pass=";
  content += v.adminPassword;
  content += '\n';
  content += "ota_pass=";
  content += v.otaPassword;
  content += '\n';
  content += "hostname=";
  content += v.hostname;
  content += '\n';
  content += "ip=";
  content += v.ip;
  content += '\n';
  content += "gateway=";
  content += v.gateway;
  content += '\n';
  content += "subnet=";
  content += v.subnet;
  content += '\n';

  File file = LittleFS.open(kConfigTempPath, "w");
  if (!file) {
    Serial.println("config open failed");
    return false;
  }

  const size_t written = file.write(reinterpret_cast<const uint8_t *>(content.c_str()), content.length());
  file.close();

  if (written != content.length()) {
    Serial.println("config write failed");
    LittleFS.remove(kConfigTempPath);
    return false;
  }

  if (LittleFS.exists(kConfigPath)) {
    if (!LittleFS.rename(kConfigPath, kConfigBackupPath)) {
      Serial.println("config backup rotate failed");
      LittleFS.remove(kConfigTempPath);
      return false;
    }
  }

  if (!LittleFS.rename(kConfigTempPath, kConfigPath)) {
    Serial.println("config rename failed");
    if (LittleFS.exists(kConfigBackupPath)) {
      LittleFS.rename(kConfigBackupPath, kConfigPath);
    }
    LittleFS.remove(kConfigTempPath);
    return false;
  }

  return true;
}

bool Config::validSsid(const String &value) {
  if (value.length() == 0 || value.length() > 32) {
    return false;
  }
  for (size_t i = 0; i < value.length(); i++) {
    const unsigned char c = static_cast<unsigned char>(value[i]);
    if (c < 0x20 || c == 0x7F) {
      return false;
    }
  }
  return true;
}

bool Config::validPassword(const String &value) {
  if (value.length() < 8 || value.length() > 63) {
    return false;
  }
  for (size_t i = 0; i < value.length(); i++) {
    const unsigned char c = static_cast<unsigned char>(value[i]);
    if (c < 0x21 || c > 0x7E) {
      return false;
    }
  }
  return true;
}

bool Config::validHostname(const String &value) {
  if (value.length() == 0 || value.length() > 32) {
    return false;
  }
  if (value.charAt(0) == '-' || value.charAt(value.length() - 1) == '-') {
    return false;
  }
  for (size_t i = 0; i < value.length(); i++) {
    const char c = value.charAt(i);
    const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    const bool digit = (c >= '0' && c <= '9');
    if (!letter && !digit && c != '-') {
      return false;
    }
  }
  return true;
}

bool Config::validIPv4(const String &value) {
  if (value.length() == 0 || value.length() > 15) {
    return false;
  }

  IPAddress address;
  if (!address.fromString(value.c_str())) {
    return false;
  }

  const bool allZero = !address[0] && !address[1] && !address[2] && !address[3];
  const bool allOnes = address[0] == 255 && address[1] == 255 &&
                       address[2] == 255 && address[3] == 255;
  return !allZero && !allOnes;
}

void Config::copy(char *dest, size_t capacity, const String &value) {
  const size_t length = value.length();
  if (length >= capacity) {
    return;
  }
  memcpy(dest, value.c_str(), length);
  dest[length] = '\0';
}
