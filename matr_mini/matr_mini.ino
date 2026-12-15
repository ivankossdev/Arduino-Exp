// ============================================================================
// matr_mini.ino
// Оглавление:
//   1. Подключения
//   2. Глобальные объекты и общие константы
//   3. Аутентификация и rate limit
//   4. HTML, CSRF и служебные HTTP-ответы
//   5. Восстановление доступа
//   6. Captive portal и проверка локального хоста
//   7. HTTP-обработчики
//   8. Инициализация и главный цикл
// ============================================================================

// ============================================================================
// 1. Подключения
// ============================================================================

#include "config.h"
#include "display.h"
#include "page.h"
#include "storage.h"
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <DNSServer.h>
#include <IPAddress.h>

// ============================================================================
// 2. Глобальные объекты и общие константы
// ============================================================================

Display matr(1);  // установка яркости

Config config;

DNSServer dnsServer;
ESP8266WebServer server(80);

const uint16_t kDnsPort = 53;

String csrfToken;

bool stationEnabled = false;
int lastStationStatus = -1;
int apChannel = 5;

const char kAdminUser[] = "admin";

// ============================================================================
// 3. Аутентификация и rate limit
// ============================================================================

constexpr uint8_t kAuthSlotCount = 8;
constexpr uint8_t kAuthMaxFailures = 5;
constexpr unsigned long kAuthWindowMs = 60000;
constexpr unsigned long kAuthBlockMs = 60000;

struct AuthSlot {
  bool used = false;
  IPAddress ip;
  uint8_t failures = 0;
  unsigned long windowStart = 0;
  unsigned long blockedUntil = 0;
};

AuthSlot authSlots[kAuthSlotCount];

AuthSlot *findAuthSlot(const IPAddress &ip) {
  AuthSlot *freeSlot = nullptr;
  for (uint8_t i = 0; i < kAuthSlotCount; i++) {
    if (authSlots[i].used && authSlots[i].ip == ip) {
      return &authSlots[i];
    }
    if (!authSlots[i].used && freeSlot == nullptr) {
      freeSlot = &authSlots[i];
    }
  }

  AuthSlot *slot = freeSlot;
  if (slot == nullptr) {
    slot = &authSlots[0];
    for (uint8_t i = 1; i < kAuthSlotCount; i++) {
      if (authSlots[i].blockedUntil < slot->blockedUntil) {
        slot = &authSlots[i];
      }
    }
  }

  slot->used = true;
  slot->ip = ip;
  slot->failures = 0;
  slot->windowStart = 0;
  slot->blockedUntil = 0;
  return slot;
}

void sendTooManyRequests() {
  server.sendHeader("Retry-After", String(kAuthBlockMs / 1000));
  server.send(429, "text/plain; charset=utf-8",
              "Слишком много неудачных попыток входа. Попробуйте позже.");
}

bool requireAuthentication() {
  const IPAddress ip = server.client().remoteIP();
  AuthSlot *slot = findAuthSlot(ip);
  const unsigned long now = millis();

  if (slot->blockedUntil != 0) {
    if (static_cast<long>(now - slot->blockedUntil) < 0) {
      sendTooManyRequests();
      return false;
    }
    slot->blockedUntil = 0;
    slot->failures = 0;
    slot->windowStart = now;
  }

  if (!server.hasHeader("Authorization")) {
    server.requestAuthentication(BASIC_AUTH, "matr_mini", "Authentication required");
    return false;
  }

  if (server.authenticate(kAdminUser, config.adminPassword())) {
    slot->failures = 0;
    slot->windowStart = 0;
    slot->blockedUntil = 0;
    return true;
  }

  if (slot->windowStart == 0 || now - slot->windowStart >= kAuthWindowMs) {
    slot->windowStart = now;
    slot->failures = 0;
  }
  slot->failures++;

  if (slot->failures >= kAuthMaxFailures) {
    slot->blockedUntil = now + kAuthBlockMs;
    slot->failures = 0;
    Serial.print("Auth blocked for ");
    Serial.println(ip.toString());
    sendTooManyRequests();
    return false;
  }

  server.requestAuthentication(BASIC_AUTH, "matr_mini", "Authentication required");
  return false;
}

// ============================================================================
// 4. HTML, CSRF и служебные HTTP-ответы
// ============================================================================

String escapeHtml(const String &value) {
  String escaped;
  escaped.reserve(value.length());

  for (size_t i = 0; i < value.length(); i++) {
    const char c = value.charAt(i);
    switch (c) {
      case '&': escaped += "&amp;"; break;
      case '<': escaped += "&lt;"; break;
      case '>': escaped += "&gt;"; break;
      case '"': escaped += "&quot;"; break;
      case '\'': escaped += "&#39;"; break;
      case '{': escaped += "&#123;"; break;
      case '}': escaped += "&#125;"; break;
      default: escaped += c; break;
    }
  }

  return escaped;
}

String extractOrigin(const String &url) {
  const int scheme = url.indexOf("://");
  if (scheme < 0) {
    return String();
  }
  const int hostStart = scheme + 3;
  const int pathStart = url.indexOf('/', hostStart);
  if (pathStart < 0) {
    return url;
  }
  return url.substring(0, pathStart);
}

bool isAllowedOrigin(const String &origin) {
  String normalized = origin;
  normalized.toLowerCase();
  if (normalized.endsWith("/")) {
    normalized.remove(normalized.length() - 1);
  }
  if (normalized.endsWith(":80")) {
    normalized.remove(normalized.length() - 3);
  }

  String host = config.hostname();
  host.toLowerCase();
  const String ipOrigin = "http://" + WiFi.softAPIP().toString();
  if (normalized == ipOrigin ||
      normalized == "http://" + host ||
      normalized == "http://" + host + ".local") {
    return true;
  }
  if (WiFi.status() == WL_CONNECTED) {
    if (normalized == "http://" + WiFi.localIP().toString()) {
      return true;
    }
  }
  return false;
}

bool isSameOriginRequest() {
  if (server.hasHeader("Origin")) {
    return isAllowedOrigin(server.header("Origin"));
  }
  if (server.hasHeader("Referer")) {
    return isAllowedOrigin(extractOrigin(server.header("Referer")));
  }
  return true;
}

bool hasValidCsrfCookie() {
  if (!server.hasHeader("Cookie")) {
    return false;
  }

  const String cookies = server.header("Cookie");
  int start = 0;
  while (start < static_cast<int>(cookies.length())) {
    int end = cookies.indexOf(';', start);
    if (end < 0) {
      end = cookies.length();
    }
    String part = cookies.substring(start, end);
    part.trim();
    if (part == "matr_csrf=" + csrfToken) {
      return true;
    }
    start = end + 1;
  }
  return false;
}

bool hasValidCsrfRequest() {
  if (server.hasArg("csrf") && server.arg("csrf") == csrfToken) {
    return true;
  }
  return hasValidCsrfCookie() && isSameOriginRequest();
}

void sendCsrfCookie() {
  server.sendHeader("Set-Cookie", "matr_csrf=" + csrfToken + "; Path=/; HttpOnly; SameSite=Strict");
}

void sendIndexPage(const String &message, const String &notice) {
  String html = String(PAGE_INDEX_HTML);
  html.replace("{{CSRF}}", csrfToken);

  const String currentMessage = String(matr.currentMessage());
  String currentDisplay;
  if (currentMessage.length() == 0) {
    currentDisplay = "(пусто)";
  } else {
    currentDisplay = escapeHtml(currentMessage);
    currentDisplay += " (";
    currentDisplay += String(static_cast<unsigned int>(currentMessage.length()));
    currentDisplay += " байт)";
  }

  html.replace("{{MESSAGE}}", escapeHtml(message));
  html.replace("{{CURRENT_MESSAGE}}", currentDisplay);
  html.replace("{{SERVER_NOTICE}}", escapeHtml(notice));

  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  sendCsrfCookie();
  server.send(200, "text/html; charset=utf-8", html);
}

void sendErrorPage(int code,
                   const String &message,
                   const String &retryValue,
                   bool showRetry,
                   const char *backUrl,
                   const char *backLabel) {
  String html;
  html.reserve(900 + (showRetry ? retryValue.length() + 160 : 0));

  html += "<!DOCTYPE html><html lang=\"ru\"><head><meta charset=\"UTF-8\">"
          "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
          "<title>Ошибка</title><style>"
          "body{font-family:'Segoe UI',Tahoma,sans-serif;background:linear-gradient(135deg,#1e3c72 0%,#2a5298 100%);"
          "min-height:100vh;display:flex;justify-content:center;align-items:center;padding:20px;margin:0;}"
          ".box{background:rgba(255,255,255,.97);padding:30px;border-radius:20px;max-width:450px;width:100%;"
          "box-shadow:0 20px 40px rgba(0,0,0,.4);}"
          "h2{color:#1e3c72;text-align:center;margin:0 0 15px;}"
          "p{color:#333;line-height:1.5;margin:0 0 15px;}"
          "input{width:100%;padding:12px 16px;border:2px solid #e0e0e0;border-radius:10px;font-size:1rem;"
          "box-sizing:border-box;background:#f5f7fa;}"
          "button{width:100%;margin-top:12px;padding:12px;border:none;border-radius:10px;"
          "background:linear-gradient(45deg,#1e3c72,#2a5298);color:#fff;font-size:1rem;font-weight:600;"
          "cursor:pointer;}a{color:#1e3c72;}.links{margin-top:15px;}"
          "</style></head><body><div class=\"box\"><h2>Ошибка</h2><p>";

  html += escapeHtml(message);
  html += "</p>";

  if (showRetry) {
    html += "<form method=\"post\" action=\"/postform/\">"
            "<input type=\"hidden\" name=\"csrf\" value=\"";
    html += csrfToken;
    html += "\"><input type=\"text\" name=\"message\" value=\"";
    html += escapeHtml(retryValue);
    html += "\" required><button type=\"submit\">Повторить</button></form>";
  }

  html += "<p class=\"links\"><a href=\"";
  html += backUrl;
  html += "\">";
  html += backLabel;
  html += "</a></p></div></body></html>";

  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  sendCsrfCookie();
  server.send(code, "text/html; charset=utf-8", html);
}

// ============================================================================
// 5. Восстановление доступа
// ============================================================================

// On NodeMCU / ESP-12E the onboard FLASH button pulls GPIO0 low.
constexpr uint8_t kRecoveryButtonPin = 0;
constexpr unsigned long kRecoveryHoldMs = 5000UL;
constexpr unsigned long kRecoveryWindowMs = 5UL * 60UL * 1000UL;

bool recoveryMode = false;
unsigned long recoveryDeadline = 0;

bool recoveryButtonDown = false;
unsigned long recoveryButtonDownAt = 0;

int currentSoftApChannel() {
  const int channel = static_cast<int>(WiFi.channel());
  return (channel >= 1 && channel <= 13) ? channel : apChannel;
}

String makeRecoverySsid() {
  String ssid = String(config.ssid()) + "-RECOVERY";
  if (ssid.length() > 32) {
    ssid.remove(32);
  }
  return ssid;
}

void enterRecoveryMode() {
  if (recoveryMode) {
    return;
  }

  const String recoverySsid = makeRecoverySsid();
  if (!WiFi.softAP(recoverySsid.c_str(), nullptr, currentSoftApChannel())) {
    Serial.println("Recovery mode: failed to open AP");
    return;
  }

  recoveryMode = true;
  recoveryDeadline = millis() + kRecoveryWindowMs;
  Serial.println("Recovery mode: AP is open for 5 minutes");
  Serial.print("Recovery SSID: ");
  Serial.println(recoverySsid);
  Serial.print("Recovery URL: http://");
  Serial.print(WiFi.softAPIP());
  Serial.println("/config");
}

void exitRecoveryMode() {
  if (!recoveryMode) {
    return;
  }

  recoveryMode = false;
  if (!WiFi.softAP(config.ssid(), config.apPassword(), currentSoftApChannel())) {
    Serial.println("Recovery mode: failed to restore AP password, restarting");
    ESP.restart();
    return;
  }
  Serial.println("Recovery mode ended");
}

void updateRecoveryMode() {
  if (recoveryMode && static_cast<long>(millis() - recoveryDeadline) >= 0) {
    exitRecoveryMode();
    return;
  }

  const bool buttonDown = digitalRead(kRecoveryButtonPin) == LOW;
  if (!buttonDown) {
    recoveryButtonDown = false;
    return;
  }

  if (!recoveryButtonDown) {
    recoveryButtonDown = true;
    recoveryButtonDownAt = millis();
    return;
  }

  if (!recoveryMode &&
      static_cast<unsigned long>(millis() - recoveryButtonDownAt) >= kRecoveryHoldMs) {
    enterRecoveryMode();
  }
}

// ============================================================================
// 6. Captive portal и проверка локального хоста
// ============================================================================

void sendPortalRedirect() {
  const String location = "http://" + server.client().localIP().toString() + "/portal";

  server.sendHeader("Location", location, true);
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  server.send(302, "text/plain", "");
  server.client().stop();
}

void handleCaptivePortalProbe() {
  sendPortalRedirect();
}

void handlePortalPage() {
  sendIndexPage(String(), String());
}

bool isLocalAddress(const String &host) {
  if (host == WiFi.softAPIP().toString()) {
    return true;
  }
  if (WiFi.status() == WL_CONNECTED && host == WiFi.localIP().toString()) {
    return true;
  }
  return false;
}

bool redirectForeignHost() {
  String host = server.hostHeader();
  const int colon = host.indexOf(':');
  if (colon >= 0) {
    host.remove(colon);
  }
  host.trim();
  host.toLowerCase();

  if (host.length() == 0 || isLocalAddress(host)) {
    return false;
  }

  String hostname = config.hostname();
  hostname.toLowerCase();
  if (host == hostname || host == hostname + ".local") {
    return false;
  }

  sendPortalRedirect();
  return true;
}

// ============================================================================
// 7. HTTP-обработчики
// ============================================================================

void handleRoot() {
  if (redirectForeignHost()) {
    return;
  }
  if (!requireAuthentication()) {
    return;
  }
  sendIndexPage(String(), String());
}

void handleForm() {
  if (!requireAuthentication()) {
    return;
  }

  if (server.method() != HTTP_POST) {
    server.sendHeader("Allow", "POST");
    sendErrorPage(405, "Метод не поддерживается", String(), false, "/", "← На главную");
    return;
  }

  if (!hasValidCsrfRequest()) {
    sendErrorPage(403,
                  "Запрос устарел. Обновите страницу и повторите отправку.",
                  String(),
                  false,
                  "/portal",
                  "← Вернуться к форме");
    return;
  }

  const String action = server.hasArg("action") ? server.arg("action") : String();

  if (action == "clear") {
    const SaveResult clearResult = matr.setMessage(String());
    if (clearResult != SaveResult::Ok) {
      if (clearResult == SaveResult::RateLimited) {
        server.sendHeader("Retry-After", String(Memory::kMinWriteIntervalMs / 1000));
        sendErrorPage(429,
                      "Сообщение изменено слишком недавно. Подождите 2 секунды и повторите.",
                      String(),
                      false,
                      "/portal",
                      "← Вернуться к форме");
      } else {
        sendErrorPage(500,
                      "Не удалось очистить сообщение: ошибка файловой системы. Подробности в Serial.",
                      String(),
                      false,
                      "/portal",
                      "← Вернуться к форме");
      }
      return;
    }

    server.sendHeader("Location", "/", true);
    server.send(303, "text/plain", "");
    return;
  }

  if (!server.hasArg("message")) {
    sendErrorPage(400, "Не передан параметр message", String(), false, "/", "← Вернуться к форме");
    return;
  }

  const String message = server.arg("message");

  if (action == "check") {
    String notice = "Длина сообщения: ";
    notice += String(static_cast<unsigned int>(message.length()));
    notice += " / ";
    notice += String(static_cast<unsigned int>(Memory::kMaxLength));
    notice += " байт.";
    if (message.length() > Memory::kMaxLength) {
      notice += " Превышает лимит.";
    }

    String prefilled = message;
    if (prefilled.length() > 1024) {
      prefilled = String();
      notice += " Текст не помещён обратно в поле.";
    }
    sendIndexPage(prefilled, notice);
    return;
  }

  if (message.length() > Memory::kMaxLength) {
    String error = "Сообщение слишком длинное: ";
    error += message.length();
    error += " байт, максимум 511.";
    const String retry = message.length() <= 1024 ? message : String();
    sendErrorPage(413, error, retry, true, "/", "← Вернуться к форме");
    return;
  }

  const SaveResult result = matr.setMessage(message);
  if (result != SaveResult::Ok) {
    if (result == SaveResult::RateLimited) {
      server.sendHeader("Retry-After", String(Memory::kMinWriteIntervalMs / 1000));
      sendErrorPage(429,
                    "Сообщение изменено слишком недавно. Подождите 2 секунды и повторите.",
                    message,
                    true,
                    "/portal",
                    "← Вернуться к форме");
    } else if (result == SaveResult::TooLong) {
      sendErrorPage(413,
                    "Сообщение слишком длинное: максимум 511 байт.",
                    message.length() <= 1024 ? message : String(),
                    true,
                    "/portal",
                    "← Вернуться к форме");
    } else {
      sendErrorPage(500,
                    "Не удалось сохранить сообщение: ошибка файловой системы. Подробности в Serial.",
                    message,
                    true,
                    "/portal",
                    "← Вернуться к форме");
    }
    return;
  }

  server.sendHeader("Location", "/", true);
  server.send(303, "text/plain", "");
}

void handleConfig() {
  const bool recoveryAccess =
      recoveryMode &&
      static_cast<long>(millis() - recoveryDeadline) < 0 &&
      server.client().localIP() == WiFi.softAPIP();
  if (!recoveryAccess && !requireAuthentication()) {
    return;
  }

  if (server.method() == HTTP_GET) {
    String html = String(PAGE_CONFIG_HTML);
    String recoveryNotice;
    if (recoveryAccess) {
      recoveryNotice =
          "<div class=\"recovery-note\"><strong>Режим восстановления.</strong> "
          "Точка доступа временно открыта (SSID с суффиксом -RECOVERY). Задайте новые "
          "пароли Wi-Fi и администратора; через 5 минут режим закроется.</div>";
    }
    html.replace("{{RECOVERY_NOTICE}}", recoveryNotice);
    html.replace("{{CSRF}}", csrfToken);
    html.replace("{{CHANNEL}}", escapeHtml(config.channel()));
    html.replace("{{HOSTNAME}}", escapeHtml(config.hostname()));
    html.replace("{{IP}}", escapeHtml(config.ip()));
    html.replace("{{GATEWAY}}", escapeHtml(config.gateway()));
    html.replace("{{SUBNET}}", escapeHtml(config.subnet()));
    const bool staOpenChecked =
        config.staSsid()[0] != '\0' && config.staPassword()[0] == '\0';
    html.replace("{{STAOPEN_CHECKED}}", staOpenChecked ? "checked" : "");
    html.replace("{{STASSID}}", escapeHtml(config.staSsid()));
    // SSID заменяется последним: в имени сети могут встретиться строки вида {{IP}}.
    html.replace("{{SSID}}", escapeHtml(config.ssid()));
    server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    server.sendHeader("Pragma", "no-cache");
    server.sendHeader("Expires", "-1");
    sendCsrfCookie();
    server.send(200, "text/html; charset=utf-8", html);
    return;
  }

  if (server.method() != HTTP_POST) {
    server.sendHeader("Allow", "GET, POST");
    sendErrorPage(405, "Метод не поддерживается", String(), false, "/config", "← Вернуться к настройкам");
    return;
  }

  if (!hasValidCsrfRequest()) {
    sendErrorPage(403,
                  "Запрос устарел. Обновите страницу настроек и повторите.",
                  String(),
                  false,
                  "/config",
                  "← Вернуться к настройкам");
    return;
  }

  String ssid = server.hasArg("ssid") ? server.arg("ssid") : String();
  String apPassword = server.hasArg("ap_password") ? server.arg("ap_password") : String();
  String apPasswordConfirm =
      server.hasArg("ap_password_confirm") ? server.arg("ap_password_confirm") : String();
  String channel = server.hasArg("channel") ? server.arg("channel") : String();
  String adminPassword = server.hasArg("admin_password") ? server.arg("admin_password") : String();
  String adminPasswordConfirm =
      server.hasArg("admin_password_confirm") ? server.arg("admin_password_confirm") : String();
  String staSsid = server.hasArg("sta_ssid") ? server.arg("sta_ssid") : String();
  String staPassword = server.hasArg("sta_password") ? server.arg("sta_password") : String();
  String staPasswordConfirm =
      server.hasArg("sta_password_confirm") ? server.arg("sta_password_confirm") : String();
  const bool staOpen = server.hasArg("sta_open");
  const bool staProvided = server.hasArg("sta_ssid");
  String hostname = server.hasArg("hostname") ? server.arg("hostname") : String();
  String ip = server.hasArg("ip") ? server.arg("ip") : String();
  String gateway = server.hasArg("gateway") ? server.arg("gateway") : String();
  String subnet = server.hasArg("subnet") ? server.arg("subnet") : String();

  ssid.trim();
  channel.trim();
  staSsid.trim();
  hostname.trim();
  ip.trim();
  gateway.trim();
  subnet.trim();

  String error;
  if (recoveryAccess && (apPassword.length() == 0 || adminPassword.length() == 0)) {
    error = "В режиме восстановления задайте новые пароли Wi-Fi и администратора";
  } else if ((apPassword.length() > 0 || apPasswordConfirm.length() > 0) &&
             apPassword != apPasswordConfirm) {
    error = "Пароли Wi-Fi не совпадают";
  } else if ((adminPassword.length() > 0 || adminPasswordConfirm.length() > 0) &&
             adminPassword != adminPasswordConfirm) {
    error = "Пароли администратора не совпадают";
  } else if (!staOpen &&
             (staPassword.length() > 0 || staPasswordConfirm.length() > 0) &&
             staPassword != staPasswordConfirm) {
    error = "Пароли домашней Wi-Fi не совпадают";
  }

  if (error.length() == 0) {
    config.apply(ssid,
                 apPassword,
                 channel,
                 adminPassword,
                 staSsid,
                 staPassword,
                 staOpen,
                 staProvided,
                 hostname,
                 ip,
                 gateway,
                 subnet,
                 error);
  }

  if (error.length() > 0) {
    String message = "Не удалось применить настройки: ";
    message += error;
    sendErrorPage(400, message, String(), false, "/config", "← Вернуться к настройкам");
    return;
  }

  String html;
  html.reserve(700);
  html += "<!DOCTYPE html><html lang=\"ru\"><head><meta charset=\"UTF-8\">"
          "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
          "<title>Настройки сохранены</title><style>"
          "body{font-family:'Segoe UI',Tahoma,sans-serif;background:linear-gradient(135deg,#1e3c72 0%,#2a5298 100%);"
          "min-height:100vh;display:flex;justify-content:center;align-items:center;padding:20px;margin:0;}"
          ".box{background:rgba(255,255,255,.97);padding:30px;border-radius:20px;max-width:450px;width:100%;"
          "box-shadow:0 20px 40px rgba(0,0,0,.4);}h2{color:#1e3c72;text-align:center;margin:0 0 15px;}"
          "p{color:#333;line-height:1.5;margin:0 0 12px;}"
          "</style></head><body><div class=\"box\"><h2>Настройки сохранены</h2>"
          "<p>Устройство перезагружается.</p><p>Новая сеть: <strong>";
  html += escapeHtml(config.ssid());
  html += "</strong><br>Веб-интерфейс: http://";
  html += escapeHtml(config.ip());
  html += "/<br>mDNS: http://";
  html += escapeHtml(config.hostname());
  html += ".local/</p>"
          "<p>Логин: <strong>admin</strong>. Пароль остаётся прежним, если поле не заполнялось.</p>"
          "</div></body></html>";

  server.send(200, "text/html; charset=utf-8", html);
  server.client().flush();
  delay(1500);
  ESP.restart();
}

void handleNotFound() {
  if (redirectForeignHost()) {
    return;
  }
  sendErrorPage(404, "Страница не найдена", String(), false, "/", "← На главную");
}

// ============================================================================
// 8. Инициализация и главный цикл
// ============================================================================

void setup() {
  Serial.begin(115200);
  Serial.println();
  pinMode(kRecoveryButtonPin, INPUT_PULLUP);

  storageBegin();
  const bool configReady = config.begin();
  const bool storageReady = matr.begin();

  if (!configReady) {
    Serial.println("Config initialization failed");
  }
  if (!storageReady) {
    Serial.println("Storage initialization failed");
  }

  Serial.println("matr_mini");
  Serial.print("AP SSID: ");
  Serial.println(config.ssid());
  Serial.print("AP password: ");
  Serial.println(config.apPassword());
  Serial.print("Admin login: ");
  Serial.print(kAdminUser);
  Serial.print(" / ");
  Serial.println(config.adminPassword());
  Serial.print("Web UI: http://");
  Serial.println(config.ip());
  Serial.print("mDNS: http://");
  Serial.print(config.hostname());
  Serial.println(".local/");

  IPAddress ip;
  IPAddress gateway;
  IPAddress subnet;
  if (!ip.fromString(config.ip()) ||
      !gateway.fromString(config.gateway()) ||
      !subnet.fromString(config.subnet())) {
    ip = IPAddress(192, 168, 0, 100);
    gateway = ip;
    subnet = IPAddress(255, 255, 255, 0);
    Serial.println("Invalid network config, using defaults");
  }

  stationEnabled = config.staSsid()[0] != '\0';
  int channel = atoi(config.channel());
  if (channel < 1 || channel > 13) {
    channel = 5;
  }
  apChannel = channel;

  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.mode(stationEnabled ? WIFI_AP_STA : WIFI_AP);
  if (!WiFi.softAPConfig(ip, gateway, subnet)) {
    Serial.println("softAPConfig failed");
  }
  if (!WiFi.softAP(config.ssid(), config.apPassword(), channel)) {
    Serial.println("softAP failed");
  }

  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());
  Serial.print("AP channel: ");
  Serial.println(channel);

  if (stationEnabled) {
    WiFi.hostname(config.hostname());
    WiFi.begin(config.staSsid(), config.staPassword());
    Serial.print("STA SSID: ");
    Serial.println(config.staSsid());
  }

  dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
  if (!dnsServer.start(kDnsPort, "*", WiFi.softAPIP())) {
    Serial.println("DNS captive portal start failed");
  }

  char token[17];
  snprintf(token, sizeof(token), "%08lX%08lX",
           static_cast<unsigned long>(ESP.random()),
           static_cast<unsigned long>(ESP.random()));
  csrfToken = token;

  server.on("/", handleRoot);
  server.on("/portal", handlePortalPage);
  server.on("/postform/", handleForm);
  server.on("/config", handleConfig);
  server.on("/generate_204", handleCaptivePortalProbe);
  server.on("/gen_204", handleCaptivePortalProbe);
  server.on("/hotspot-detect.html", handleCaptivePortalProbe);
  server.on("/library/test/success.html", handleCaptivePortalProbe);
  server.on("/connecttest.txt", handleCaptivePortalProbe);
  server.on("/ncsi.txt", handleCaptivePortalProbe);
  server.on("/redirect", handleCaptivePortalProbe);
  server.on("/fwlink", handleCaptivePortalProbe);
  server.on("/success.txt", handleCaptivePortalProbe);
  server.on("/canonical.html", handleCaptivePortalProbe);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started");

  if (!MDNS.begin(config.hostname())) {
    Serial.println("mDNS start failed");
  } else {
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS started");
  }

  matr.setScore(100);
}

void loop() {
  updateRecoveryMode();

  if (stationEnabled) {
    const int status = static_cast<int>(WiFi.status());
    if (status != lastStationStatus) {
      lastStationStatus = status;
      if (status == WL_CONNECTED) {
        Serial.print("STA connected: ");
        Serial.println(WiFi.localIP());
      } else {
        Serial.print("STA status: ");
        Serial.println(status);
      }
    }
  }

  dnsServer.processNextRequest();
  server.handleClient();
  MDNS.update();
  matr.pollSerial();
  matr.scrollLeftString();
}
