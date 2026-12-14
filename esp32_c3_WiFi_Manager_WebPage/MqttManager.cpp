#include "MqttManager.h"

MqttCallback MqttManager::_callback = nullptr;

// === ИЗМЕНЕНИЕ: определение статического колбэка (пере)подключения ===
MqttConnectedCallback MqttManager::_onConnected = nullptr;
// === КОНЕЦ ИЗМЕНЕНИЯ ===

MqttManager::MqttManager()
    : _port(1883), _mqttClient(_wifiClient) {}

bool MqttManager::begin(const String& server, int port,
                        const String& user, const String& password,
                        const String& deviceKey,
                        const String& cmdTopic, const String& stateTopic,
                        const String& onlineTopic) {
    _server = server;
    _port = port;
    _user = user;
    _password = password;
    _deviceKey = deviceKey;
    _cmdTopic = cmdTopic;
    _stateTopic = stateTopic;
    _onlineTopic = onlineTopic;

    _mqttClient.setServer(_server.c_str(), _port);
    _mqttClient.setCallback(staticCallback);
    _mqttClient.setBufferSize(1024);
    _mqttClient.setKeepAlive(30);
    return true;
}

void MqttManager::setCallback(MqttCallback callback) {
    _callback = callback;
}

// === ИЗМЕНЕНИЕ: реализация регистрации колбэка (пере)подключения ===
void MqttManager::setOnConnected(MqttConnectedCallback callback) {
    _onConnected = callback;
}
// === КОНЕЦ ИЗМЕНЕНИЯ ===

// === ИЗМЕНЕНИЕ (п.1.2): публичная подписка на топик ===
// Используется AppState для подписки на state-топик после (пере)подключения.
bool MqttManager::subscribe(const String& topic) {
    if (!_mqttClient.connected()) return false;
    if (topic.length() == 0) return false;
    return _mqttClient.subscribe(topic.c_str());
}
// === КОНЕЦ ИЗМЕНЕНИЯ ===

void MqttManager::staticCallback(char* topic, byte* payload, unsigned int length) {
    String message;
    for (unsigned int i = 0; i < length; i++) {
        message += (char)payload[i];
    }
    if (_callback) {
        _callback(String(topic), message);
    }
}

void MqttManager::update() {
    if (WiFi.status() != WL_CONNECTED) {
        return;
    }
    if (!_mqttClient.connected()) {
        reconnect();
    }
    _mqttClient.loop();
}

bool MqttManager::isConnected() {
    return _mqttClient.connected();
}

// --- ПЕРЕПОДКЛЮЧЕНИЕ: backoff до 60 с, без остановки после N попыток ---
void MqttManager::reconnect() {
    static int attempts = 0;
    static unsigned long lastAttemptTime = 0;
    const unsigned long BASE_DELAY = 1000;

    if (WiFi.status() != WL_CONNECTED) {
        attempts = 0;
        return;
    }

    unsigned long delayMs = BASE_DELAY;
    for (int i = 1; i < attempts && delayMs < 60000; ++i) {
        delayMs *= 2;
    }
    if (delayMs > 60000) delayMs = 60000;

    if (attempts > 0 && millis() - lastAttemptTime < delayMs) {
        return;
    }

    Serial.print("Попытка подключения к MQTT брокеру... (попытка ");
    Serial.print(attempts + 1);
    Serial.println(")");

    // Для новых устройств client ID обязан совпадать с DeviceKey:
    // ACL использует pattern devices/%c/... .
    String clientId = _deviceKey.length() > 0
        ? _deviceKey
        : "ESP32_Client_" + String(random(0xffff), HEX);

    bool connected;
    if (_onlineTopic.length() > 0) {
        // LWT: broker опубликует "offline" retained, если связь оборвётся.
        connected = _mqttClient.connect(
            clientId.c_str(),
            _user.c_str(),
            _password.c_str(),
            _onlineTopic.c_str(),
            1,       // will QoS
            true,    // will retain
            "offline");
    } else {
        connected = _mqttClient.connect(
            clientId.c_str(),
            _user.c_str(),
            _password.c_str());
    }

    if (connected) {
        Serial.println(" УСПЕШНО!");

        if (_onlineTopic.length() > 0) {
            _mqttClient.publish(_onlineTopic.c_str(), "online", true);
        }

        if (_mqttClient.subscribe(_cmdTopic.c_str(), 1)) {
            Serial.printf("Подписались на топик: %s\n", _cmdTopic.c_str());
        } else {
            Serial.println("Ошибка подписки на топик!");
        }

        if (_onConnected) {
            _onConnected();
        }

        attempts = 0;
        lastAttemptTime = 0;
    } else {
        Serial.printf(" Провал, rc=%d\n", _mqttClient.state());
        attempts++;
        lastAttemptTime = millis();
        Serial.printf("Следующая попытка через %lu секунд\n", delayMs / 1000);
    }
}

bool MqttManager::publishRaw(const String& topic, const String& payload, bool retained) {
    if (!_mqttClient.connected() || topic.length() == 0) return false;
    return _mqttClient.publish(topic.c_str(), payload.c_str(), retained);
}

bool MqttManager::publishState(const String& message, bool retained) {
    return publishRaw(_stateTopic, message, retained);
}