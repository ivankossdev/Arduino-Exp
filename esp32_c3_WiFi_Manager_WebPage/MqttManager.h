#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <functional>

typedef std::function<void(const String& topic, const String& payload)> MqttCallback;

// === ИЗМЕНЕНИЕ: новый тип колбэка для события успешного (пере)подключения ===
typedef std::function<void()> MqttConnectedCallback;
// === КОНЕЦ ИЗМЕНЕНИЯ ===

class MqttManager {
public:
    MqttManager();
    ~MqttManager() = default;

    bool begin(const String& server, int port,
               const String& user, const String& password,
               const String& deviceKey,
               const String& cmdTopic, const String& stateTopic,
               const String& onlineTopic);

    static void setCallback(MqttCallback callback);

    // === ИЗМЕНЕНИЕ: регистрация колбэка, вызываемого после успешного (пере)подключения ===
    static void setOnConnected(MqttConnectedCallback callback);
    // === КОНЕЦ ИЗМЕНЕНИЯ ===

    void update();

    bool publishState(const String& message, bool retained = true);
    bool publishRaw(const String& topic, const String& payload, bool retained);
    bool isConnected();  

    // === ИЗМЕНЕНИЕ (п.1.2): публичная подписка на произвольный топик ===
    // Нужна AppState, чтобы подписаться на топик состояния и прочитать
    // retained-значение сразу после (пере)подключения к брокеру.
    bool subscribe(const String& topic);
    // === КОНЕЦ ИЗМЕНЕНИЯ ===

    void reconnect();

private:
    WiFiClient _wifiClient;
    PubSubClient _mqttClient;

    String _server;
    int _port;
    String _user;
    String _password;
    String _deviceKey;
    String _cmdTopic;
    String _stateTopic;
    String _onlineTopic;

    static MqttCallback _callback;

    // === ИЗМЕНЕНИЕ: статический колбэк на (пере)подключение ===
    static MqttConnectedCallback _onConnected;
    // === КОНЕЦ ИЗМЕНЕНИЯ ===

    static void staticCallback(char* topic, byte* payload, unsigned int length);
    void internalCallback(const String& topic, const String& payload);
};

#endif