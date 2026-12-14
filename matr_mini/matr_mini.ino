#include "config.h"
#include "display.h"
#include "page.h"
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <ArduinoOTA.h>
#include <DNSServer.h>

Display matr(1);  // установка яркости

Config config;

DNSServer dnsServer;
ESP8266WebServer server(80);

const uint16_t kDnsPort = 53;

const char kAdminUser[] = "admin";

bool requireAuthentication() {
  if (server.authenticate(kAdminUser, config.adminPassword())) {
    return true;
  }
  server.requestAuthentication(BASIC_AUTH, "matr_mini", "Authentication required");
  return false;
}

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
      default: escaped += c; break;
    }
  }

  return escaped;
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
            "<input type=\"text\" name=\"message\" value=\"";
    html += escapeHtml(retryValue);
    html += "\" required><button type=\"submit\">Повторить</button></form>";
  }

  html += "<p class=\"links\"><a href=\"";
  html += backUrl;
  html += "\">";
  html += backLabel;
  html += "</a></p></div></body></html>";

  server.send(code, "text/html; charset=utf-8", html);
}

void sendPortalRedirect() {
  const String location = "http://" + WiFi.softAPIP().toString() + "/portal";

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
  server.send_P(200, "text/html; charset=utf-8", PAGE_INDEX_HTML);
}

bool redirectForeignHost() {
  String host = server.hostHeader();
  const int colon = host.indexOf(':');
  if (colon >= 0) {
    host.remove(colon);
  }
  host.trim();
  host.toLowerCase();

  if (host.length() == 0 || host == WiFi.softAPIP().toString()) {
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

void handleRoot() {
  if (redirectForeignHost()) {
    return;
  }
  if (!requireAuthentication()) {
    return;
  }
  server.send_P(200, "text/html; charset=utf-8", PAGE_INDEX_HTML);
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

  if (!server.hasArg("message")) {
    sendErrorPage(400, "Не передан параметр message", String(), true, "/", "← Вернуться к форме");
    return;
  }

  String message = server.arg("message");
  message.trim();

  if (message.length() > Memory::kMaxLength) {
    String error = "Сообщение слишком длинное: ";
    error += message.length();
    error += " байт, максимум 511.";
    const String retry = message.length() <= 1024 ? message : String();
    sendErrorPage(413, error, retry, true, "/", "← Вернуться к форме");
    return;
  }

  if (!matr.setMessage(message)) {
    sendErrorPage(500,
                  "Не удалось сохранить сообщение: ошибка файловой системы. Подробности в Serial.",
                  message,
                  true,
                  "/",
                  "← Вернуться к форме");
    return;
  }

  server.sendHeader("Location", "/", true);
  server.send(303, "text/plain", "");
}

void handleConfig() {
  if (!requireAuthentication()) {
    return;
  }

  if (server.method() == HTTP_GET) {
    String html = String(PAGE_CONFIG_HTML);
    html.replace("{{HOSTNAME}}", escapeHtml(config.hostname()));
    html.replace("{{IP}}", escapeHtml(config.ip()));
    html.replace("{{GATEWAY}}", escapeHtml(config.gateway()));
    html.replace("{{SUBNET}}", escapeHtml(config.subnet()));
    // SSID заменяется последним: в имени сети могут встретиться строки вида {{IP}}.
    html.replace("{{SSID}}", escapeHtml(config.ssid()));
    server.send(200, "text/html; charset=utf-8", html);
    return;
  }

  if (server.method() != HTTP_POST) {
    server.sendHeader("Allow", "GET, POST");
    sendErrorPage(405, "Метод не поддерживается", String(), false, "/config", "← Вернуться к настройкам");
    return;
  }

  String ssid = server.hasArg("ssid") ? server.arg("ssid") : String();
  String apPassword = server.hasArg("ap_password") ? server.arg("ap_password") : String();
  String adminPassword = server.hasArg("admin_password") ? server.arg("admin_password") : String();
  String hostname = server.hasArg("hostname") ? server.arg("hostname") : String();
  String ip = server.hasArg("ip") ? server.arg("ip") : String();
  String gateway = server.hasArg("gateway") ? server.arg("gateway") : String();
  String subnet = server.hasArg("subnet") ? server.arg("subnet") : String();

  ssid.trim();
  hostname.trim();
  ip.trim();
  gateway.trim();
  subnet.trim();

  String error;
  if (!config.apply(ssid, apPassword, adminPassword, hostname, ip, gateway, subnet, error)) {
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

void setup() {
  Serial.begin(115200);
  Serial.println();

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

  WiFi.mode(WIFI_AP);
  if (!WiFi.softAPConfig(ip, gateway, subnet)) {
    Serial.println("softAPConfig failed");
  }
  if (!WiFi.softAP(config.ssid(), config.apPassword(), 5)) {
    Serial.println("softAP failed");
  }

  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());

  dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
  if (!dnsServer.start(kDnsPort, "*", WiFi.softAPIP())) {
    Serial.println("DNS captive portal start failed");
  }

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

  ArduinoOTA.setHostname(config.hostname());
  ArduinoOTA.setPassword(config.adminPassword());
  ArduinoOTA.onStart([]() { Serial.println("OTA: start"); });
  ArduinoOTA.onEnd([]() { Serial.println("OTA: done"); });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("OTA: error %u\n", static_cast<unsigned int>(error));
  });
  ArduinoOTA.begin();
  MDNS.addService("http", "tcp", 80);
  Serial.println("OTA and mDNS started");

  matr.setScore(100);
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
  ArduinoOTA.handle();
  matr.pollSerial();
  matr.scrollLeftString();
}
