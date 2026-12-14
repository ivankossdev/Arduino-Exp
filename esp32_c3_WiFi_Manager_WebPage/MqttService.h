#ifndef MQTT_SERVICE_H
#define MQTT_SERVICE_H

#include <Arduino.h>
#include "MqttManager.h"
#include "MqttCredentials.h"
#include "StateManager.h"

// Тип колбэка для обработки входящих MQTT-сообщений
typedef std::function<void(const String& topic, const String& payload)> MqttMessageCallback;

// === ИЗМЕНЕНИЕ: тип колбэка для события успешного (пере)подключения к брокеру ===
typedef std::function<void()> MqttConnectedCallback;
// === КОНЕЦ ИЗМЕНЕНИЯ ===

class MqttService {
public:
    MqttService(StateManager& stateManager);

    // --- Инициализация ---
    bool begin(); // использует сохранённые настройки
    bool begin(const String& server, int port,
               const String& user, const String& password,
               const String& cmdTopic, const String& stateTopic);
    bool configure(const String& server, int port,
                   const String& user, const String& password,
                   const String& cmdTopic, const String& stateTopic);
    bool configure(const String& server, int port,
                   const String& user, const String& password,
                   const String& deviceKey);
    bool saveCredentials();
    bool loadCredentials();
    MqttCredentials& getCredentials() { return _credentials; }

    // --- Обновление (вызывается из loop) ---
    void update();

    // --- Публикация ---
    bool publishState(const String& message, bool retained = true);
    bool publishStatus(const String& json, bool retained = true);
    bool publishHeartbeat(const String& json);

    // --- Топики и режим ---
    String getCmdTopic() const { return _cmdTopic; }
    String getStateTopic() const { return _stateTopic; }
    String getOnlineTopic() const { return _onlineTopic; }
    String getHeartbeatTopic() const { return _heartbeatTopic; }
    bool isDeviceMode() const;

    // --- Статус ---
    bool isConnected();

    // --- Установка колбэка для входящих сообщений ---
    void setMessageCallback(MqttMessageCallback callback);

    // === ИЗМЕНЕНИЕ: установка внешнего колбэка на успешное (пере)подключение ===
    void setOnConnected(MqttConnectedCallback callback);
    // === КОНЕЦ ИЗМЕНЕНИЯ ===

    // === ИЗМЕНЕНИЕ (п.1.2): подписка на топик состояния ===
    // Обёртка над MqttManager::subscribe для подписки на state-топик с целью
    // чтения retained-значения после (пере)подключения.
    bool subscribeState();
    // === КОНЕЦ ИЗМЕНЕНИЯ ===

private:
    StateManager& _stateManager;
    MqttManager _manager;
    MqttCredentials _credentials;
    MqttMessageCallback _messageCallback;

    String _cmdTopic;
    String _stateTopic;
    String _onlineTopic;
    String _heartbeatTopic;

    // === ИЗМЕНЕНИЕ: храним внешний колбэк (пере)подключения ===
    MqttConnectedCallback _connectedCallback;
    // === КОНЕЦ ИЗМЕНЕНИЯ ===

    // Приватный обработчик (вызывается из статического колбэка MqttManager)
    void handleMessage(const String& topic, const String& payload);
};

#endif