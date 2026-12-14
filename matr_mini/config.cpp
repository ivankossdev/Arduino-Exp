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

  String networkError;
  if (!networkConsistent(values, networkError)) {
    Serial.print("config network repair: ");
    Serial.println(networkError);
    snprintf(values.ip, sizeof(values.ip), "192.168.0.100");
    snprintf(values.gateway, sizeof(values.gateway), "192.168.0.100");
    snprintf(values.subnet, sizeof(values.subnet), "255.255.255.0");
    if (LittleFS.exists(kConfigPath)) {
      LittleFS.remove(kConfigPath);
    }
    if (!writeFile(values)) {
      Serial.println("config network repair failed");
      return false;
    }
  }

  return true;
}

bool Config::apply(const String &ssid,
                   const String &apPassword,
                   const String &channel,
                   const String &adminPassword,
                   const String &otaPassword,
                   const String &staSsid,
                   const String &staPassword,
                   bool staOpen,
                   bool staProvided,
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

  if (channel.length() > 0) {
    if (!validChannel(channel)) {
      error = "Канал Wi-Fi: целое число от 1 до 13";
      return false;
    }
    copy(candidate.channel, sizeof(candidate.channel), channel);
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

  if (staProvided) {
    String trimmedStaSsid = staSsid;
    trimmedStaSsid.trim();
    if (trimmedStaSsid.length() == 0) {
      candidate.staSsid[0] = '\0';
      candidate.staPassword[0] = '\0';
    } else {
      if (!validSsid(trimmedStaSsid)) {
        error = "SSID домашней сети: 1–32 байта, без управляющих символов";
        return false;
      }
      copy(candidate.staSsid, sizeof(candidate.staSsid), trimmedStaSsid);

      if (staOpen) {
        candidate.staPassword[0] = '\0';
      } else if (staPassword.length() > 0) {
        if (!validPassword(staPassword)) {
          error = "Пароль Wi-Fi STA: 8–63 печатных ASCII-символа без пробелов";
          return false;
        }
        copy(candidate.staPassword, sizeof(candidate.staPassword), staPassword);
      } else if (candidate.staPassword[0] == '\0') {
        error = "Укажите пароль Wi-Fi STA или отметьте «Открытая сеть»";
        return false;
      }
    }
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

  String networkError;
  if (!networkConsistent(candidate, networkError)) {
    error = networkError;
    return false;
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
  snprintf(v.channel, sizeof(v.channel), "5");
  snprintf(v.hostname, sizeof(v.hostname), "matr-%06lx", chip);
  v.staSsid[0] = '\0';
  v.staPassword[0] = '\0';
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
  bool seenChannel = false;
  bool seenAdminPassword = false;
  bool seenOtaPassword = false;
  bool seenStaSsid = false;
  bool seenStaPassword = false;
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
    } else if (key == "channel") {
      if (validChannel(value)) {
        copy(v.channel, sizeof(v.channel), value);
        seenChannel = true;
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
    } else if (key == "sta_ssid") {
      if (value.length() == 0 || validSsid(value)) {
        copy(v.staSsid, sizeof(v.staSsid), value);
        seenStaSsid = true;
      }
    } else if (key == "sta_pass") {
      if (value.length() == 0 || validPassword(value)) {
        copy(v.staPassword, sizeof(v.staPassword), value);
        seenStaPassword = true;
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

  if (v.staSsid[0] == '\0') {
    v.staPassword[0] = '\0';
  }

  return seenSsid && seenApPassword && seenChannel && seenAdminPassword &&
         seenOtaPassword && seenStaSsid && seenStaPassword &&
         seenHostname && seenIp && seenGateway && seenSubnet;
}

bool Config::writeFile(const Values &v) {
  String content;
  content.reserve(520);
  content += "ssid=";
  content += v.ssid;
  content += '\n';
  content += "ap_pass=";
  content += v.apPassword;
  content += '\n';
  content += "channel=";
  content += v.channel;
  content += '\n';
  content += "admin_pass=";
  content += v.adminPassword;
  content += '\n';
  content += "ota_pass=";
  content += v.otaPassword;
  content += '\n';
  content += "sta_ssid=";
  content += v.staSsid;
  content += '\n';
  content += "sta_pass=";
  content += v.staPassword;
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

bool Config::validChannel(const String &value) {
  if (value.length() == 0 || value.length() > 2) {
    return false;
  }
  for (size_t i = 0; i < value.length(); i++) {
    const char c = value.charAt(i);
    if (c < '0' || c > '9') {
      return false;
    }
  }
  const int channel = value.toInt();
  return channel >= 1 && channel <= 13;
}

bool Config::networkConsistent(const Values &v, String &error) {
  IPAddress ipAddress;
  IPAddress gatewayAddress;
  IPAddress subnetAddress;
  if (!ipAddress.fromString(v.ip) ||
      !gatewayAddress.fromString(v.gateway) ||
      !subnetAddress.fromString(v.subnet)) {
    error = "Некорректный IP-адрес, шлюз или маска";
    return false;
  }

  const uint32_t ip = (static_cast<uint32_t>(ipAddress[0]) << 24) |
                      (static_cast<uint32_t>(ipAddress[1]) << 16) |
                      (static_cast<uint32_t>(ipAddress[2]) << 8) |
                      static_cast<uint32_t>(ipAddress[3]);
  const uint32_t gateway = (static_cast<uint32_t>(gatewayAddress[0]) << 24) |
                           (static_cast<uint32_t>(gatewayAddress[1]) << 16) |
                           (static_cast<uint32_t>(gatewayAddress[2]) << 8) |
                           static_cast<uint32_t>(gatewayAddress[3]);
  const uint32_t mask = (static_cast<uint32_t>(subnetAddress[0]) << 24) |
                        (static_cast<uint32_t>(subnetAddress[1]) << 16) |
                        (static_cast<uint32_t>(subnetAddress[2]) << 8) |
                        static_cast<uint32_t>(subnetAddress[3]);

  const uint32_t invertedMask = ~mask;
  if (mask == 0 || mask == 0xFFFFFFFFu || (invertedMask & (invertedMask + 1)) != 0) {
    error = "Маска подсети должна быть непрерывной";
    return false;
  }

  if ((ip & mask) != (gateway & mask)) {
    error = "IP-адрес и шлюз должны быть в одной подсети";
    return false;
  }

  return true;
}

void Config::copy(char *dest, size_t capacity, const String &value) {
  const size_t length = value.length();
  if (length >= capacity) {
    return;
  }
  memcpy(dest, value.c_str(), length);
  dest[length] = '\0';
}
