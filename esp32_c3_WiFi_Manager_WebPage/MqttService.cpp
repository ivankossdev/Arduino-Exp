#include "MqttService.h"

// === ИЗМЕНЕНИЕ: инициализируем новый колбэк в списке инициализации ===
MqttService::MqttService(StateManager& stateManager)
    : _stateManager(stateManager), _messageCallback(nullptr),
      _connectedCallback(nullptr) {}
// === КОНЕЦ ИЗМЕНЕНИЯ ===

// --- Инициализация с сохранёнными настройками ---
bool MqttService::begin() {
    if (!loadCredentials()) {
        Serial.println("⚠️ Нет сохранённых настроек MQTT.");
        return false;
    }

    String server = _credentials.getServer();
    int port = _credentials.getPort();
    String user = _credentials.getUser();
    String password = _credentials.getPassword();
    String deviceKey = _credentials.getDeviceKey();

    if (server.length() == 0) {
        Serial.println("⚠️ Сервер MQTT не задан.");
        return false;
    }

    if (deviceKey.length() > 0) {
        _cmdTopic       = "devices/" + deviceKey + "/command";
        _stateTopic     = "devices/" + deviceKey + "/status";
        _onlineTopic    = "devices/" + deviceKey + "/online";
        _heartbeatTopic = "devices/" + deviceKey + "/heartbeat";
    } else {
        // Legacy-режим: старые home/lamp/* и произвольный client ID.
        _cmdTopic       = _credentials.getCmdTopic();
        _stateTopic     = _credentials.getStateTopic();
        _onlineTopic    = "";
        _heartbeatTopic = "";
    }

    bool result = _manager.begin(server, port, user, password, deviceKey,
                                 _cmdTopic, _stateTopic, _onlineTopic);
    if (result) {
        // Устанавливаем колбэк для входящих сообщений
        MqttManager::setCallback([this](const String& topic, const String& payload) {
            this->handleMessage(topic, payload);
        });

        // === ИЗМЕНЕНИЕ: пробрасываем колбэк (пере)подключения от менеджера наружу ===
        // MqttManager уведомляет нас о факте подключения — мы, в свою очередь,
        // вызываем внешний _connectedCallback, который установлен через
        // setOnConnected(). Так AppState получает шанс синхронизировать лампу
        // с retained-состоянием брокера.
        MqttManager::setOnConnected([this]() {
            if (this->_connectedCallback) {
                this->_connectedCallback();
            }
        });
        // === КОНЕЦ ИЗМЕНЕНИЯ ===

        Serial.println("MQTT Manager инициализирован с сохранёнными настройками");
    } else {
        Serial.println("Ошибка инициализации MQTT Manager");
    }
    return result;
}

// --- Инициализация с параметрами (сохраняет их) ---
bool MqttService::begin(const String& server, int port,
                        const String& user, const String& password,
                        const String& cmdTopic, const String& stateTopic) {
    if (!configure(server, port, user, password, cmdTopic, stateTopic)) {
        Serial.println("Ошибка сохранения настроек MQTT");
        return false;
    }
    return begin();
}

// --- Сохранение настроек в объект и в Preferences ---
bool MqttService::configure(const String& server, int port,
                            const String& user, const String& password,
                            const String& cmdTopic, const String& stateTopic) {
    _credentials.setServer(server);
    _credentials.setPort(port);
    _credentials.setUser(user);
    _credentials.setPassword(password);
    _credentials.setCmdTopic(cmdTopic);
    _credentials.setStateTopic(stateTopic);
    // Явно выключаем новый режим при сохранении legacy-настроек.
    _credentials.setDeviceKey("");
    return saveCredentials();
}

bool MqttService::configure(const String& server, int port,
                            const String& user, const String& password,
                            const String& deviceKey) {
    _credentials.setServer(server);
    _credentials.setPort(port);
    _credentials.setUser(user);
    _credentials.setPassword(password);

    if (deviceKey.length() > 0) {
        // Сохраняем вычисленные топики, чтобы веб-интерфейс показывал их.
        _credentials.setCmdTopic("devices/" + deviceKey + "/command");
        _credentials.setStateTopic("devices/" + deviceKey + "/status");
    }

    _credentials.setDeviceKey(deviceKey);
    return saveCredentials();
}

bool MqttService::saveCredentials() {
    return _credentials.save();
}

bool MqttService::loadCredentials() {
    return _credentials.load();
}

// --- Обновление (вызывается из loop) ---
void MqttService::update() {
    _manager.update();
}

// --- Публикация ---
bool MqttService::publishState(const String& message, bool retained) {
    return _manager.publishState(message, retained);
}

bool MqttService::publishStatus(const String& json, bool retained) {
    return _manager.publishRaw(_stateTopic, json, retained);
}

bool MqttService::publishHeartbeat(const String& json) {
    return _manager.publishRaw(_heartbeatTopic, json, false);
}

bool MqttService::isDeviceMode() const {
    return _credentials.getDeviceKey().length() > 0;
}

// --- Статус ---
bool MqttService::isConnected() {
    return _manager.isConnected();
}

// --- Установка внешнего колбэка ---
void MqttService::setMessageCallback(MqttMessageCallback callback) {
    _messageCallback = callback;
}

// === ИЗМЕНЕНИЕ: реализация установки внешнего колбэка (пере)подключения ===
void MqttService::setOnConnected(MqttConnectedCallback callback) {
    _connectedCallback = callback;
}
// === КОНЕЦ ИЗМЕНЕНИЯ ===

// === ИЗМЕНЕНИЕ (п.1.2): подписка на топик состояния ===
// Возвращает false, если топик пуст или клиент не подключён — в этих случаях
// читать retained бессмысленно.
bool MqttService::subscribeState() {
    if (_stateTopic.length() == 0) {
        Serial.println("⚠️ MQTT: state-топик не задан, пропускаем подписку на retained.");
        return false;
    }
    return _manager.subscribe(_stateTopic);
}
// === КОНЕЦ ИЗМЕНЕНИЯ ===

// --- Приватный обработчик входящих сообщений ---
void MqttService::handleMessage(const String& topic, const String& payload) {
    Serial.printf("MQTT получено: топик=%s, сообщение=%s\n", topic.c_str(), payload.c_str());

    // Если зарегистрирован внешний колбэк – вызываем его
    if (_messageCallback) {
        _messageCallback(topic, payload);
    } else {
        // Встроенная обработка (для совместимости со старой логикой)
        // Оставлена как есть; основной путь идёт через _messageCallback → AppState.
        if (topic == "home/lamp/command") {
            if (payload == "ON") {
                Serial.println("Lamp ON");
                publishState("ON");
            } else if (payload == "OFF") {
                Serial.println("Lamp OFF");
                publishState("OFF");
            }
        }
    }
}