#include "display.h"
#include "page.h"
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

Display matr(1);  // установка яркости

const char *ssid = "RunString";
const char *password = "12345678";

ESP8266WebServer server(80);

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", PAGE_INDEX_HTML);
}

void handleForm() {
  if (server.method() != HTTP_POST) {
    server.sendHeader("Allow", "POST");
    server.send(405, "text/plain", "Method Not Allowed");
    return;
  }

  if (!server.hasArg("message")) {
    server.send(400, "text/plain", "Missing 'message' argument");
    return;
  }

  String message = server.arg("message");
  message.trim();

  if (message.length() > Memory::kMaxLength) {
    server.send(413, "text/plain", "Message is too long: maximum is 511 UTF-8 bytes");
    return;
  }

  if (!matr.setMessage(message)) {
    server.send(500, "text/plain", "Failed to save message");
    return;
  }

  server.sendHeader("Location", "/", true);
  server.send(303, "text/plain", "");
}

void handleNotFound() {
  server.send(404, "text/plain", "File Not Found");
}

void setup() {
  Serial.begin(115200);

  Serial.print("Configuring access point...\n");

  IPAddress ip(192, 168, 0, 100);
  IPAddress gateway(192, 168, 0, 100);
  IPAddress subnet(255, 255, 255, 0);

  WiFi.softAPConfig(ip, gateway, subnet);
  WiFi.softAP(ssid, password, 5);

  IPAddress myIP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(myIP);

  server.on("/", handleRoot);
  server.on("/postform/", handleForm);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started");

  matr.begin();
  matr.setScore(100);
}

void loop() {
  server.handleClient();
  matr.pollSerial();
  matr.update();
  matr.scrollLeftString();
}
