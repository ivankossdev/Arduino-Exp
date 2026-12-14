#pragma once

#include <Arduino.h>

class Config {
public:
  bool begin();
  const char *ssid() const { return values.ssid; }
  const char *apPassword() const { return values.apPassword; }
  const char *channel() const { return values.channel; }
  const char *adminPassword() const { return values.adminPassword; }
  const char *otaPassword() const { return values.otaPassword; }
  const char *staSsid() const { return values.staSsid; }
  const char *staPassword() const { return values.staPassword; }
  const char *hostname() const { return values.hostname; }
  const char *ip() const { return values.ip; }
  const char *gateway() const { return values.gateway; }
  const char *subnet() const { return values.subnet; }

  bool apply(const String &ssid,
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
             String &error);

private:
  struct Values {
    char ssid[33];
    char apPassword[64];
    char channel[4];
    char adminPassword[64];
    char otaPassword[64];
    char staSsid[33];
    char staPassword[64];
    char hostname[33];
    char ip[16];
    char gateway[16];
    char subnet[16];
  };

  static void defaults(Values &v);
  static bool loadFile(Values &v, const char *path);
  static bool writeFile(const Values &v);
  static bool validSsid(const String &value);
  static bool validPassword(const String &value);
  static bool validHostname(const String &value);
  static bool validIPv4(const String &value);
  static bool validChannel(const String &value);
  static bool networkConsistent(const Values &v, String &error);
  static void copy(char *dest, size_t capacity, const String &value);

  bool mounted = false;
  Values values{};
};
