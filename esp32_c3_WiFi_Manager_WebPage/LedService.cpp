#include "LedService.h"
#include <ArduinoJson.h>

static const char* FIRMWARE_VERSION = "1.1.0";

LedService::LedService(MqttService& mqttService)
    : _mqttService(mqttService)
{
    // === ШАГ 3: регистрируем себя как подписчика на (пере)подключение MQTT ===
    // Раньше эту лямбду ставил AppState в конструкторе. Теперь LedService
    // сам о себе заботится — AppState не знает про retained-синхронизацию.
    _mqttService.setOnConnected([this]() {
        this->onMqttConnected();
    });
}

bool LedService::begin(int pin, bool activeLow) {
    // === ШАГ 2: логика перенесена из AppState::beginLed ===
    bool ok = _led.begin(pin, activeLow);
    if (ok) {
        _led.setMode(LED_OFF);  // стартуем выключенным
    }
    return ok;
}

void LedService::update() {
    _led.update();

    if (_mqttService.isDeviceMode()) {
        // Новый протокол: устройство само публикует heartbeat.
        if (_mqttService.isConnected() && millis() - _lastHeartbeat >= 30000) {
            _lastHeartbeat = millis();
            _mqttService.publishHeartbeat("{\"v\":1}");
        }
        return;
    }

    // Legacy: ждём retained-state и по таймауту публикуем своё состояние.
    if (_awaitingRetained && millis() - _connectedAt > _retainedTimeout) {
        _awaitingRetained = false;
        bool on = _led.getState();
        Serial.printf("⏱️ Retained-состояние не получено — публикуем своё: %s\n",
                      on ? "ON" : "OFF");
        _mqttService.publishState(on ? "ON" : "OFF");
    }
}

void LedService::set(bool on) {
    set(on, "local", "");
}

void LedService::set(bool on, const String& reason, const String& commandId) {
    _led.setMode(on ? LED_ON : LED_OFF);

    if (!_mqttService.isConnected()) {
        return;
    }

    if (_mqttService.isDeviceMode()) {
        publishStatus(reason, commandId);
    } else {
        // Legacy: старый Dashboard/прошивка ждут просто ON/OFF.
        _mqttService.publishState(on ? "ON" : "OFF");
    }
}

bool LedService::isOn() const {
    return _led.getState();
}

void LedService::onMqttConnected() {
    _lastHeartbeat = millis();

    if (_mqttService.isDeviceMode()) {
        // Новый протокол: устройство — источник истины. Retained status
        // не читаем, а сразу публикуем текущее состояние.
        _awaitingRetained = false;
        Serial.println("🔄 MQTT подключён — публикуем boot-status");
        publishStatus("boot", "");
        return;
    }

    // Legacy: подписываемся на state-топик и ждём retained.
    Serial.println("🔄 MQTT (пере)подключён — ожидаем retained-состояние из state-топика");
    _connectedAt = millis();
    _awaitingRetained = true;
    _mqttService.subscribeState();
}

bool LedService::handleMqttMessage(const String& topic, const String& payload) {
    const String& stateTopic = _mqttService.getStateTopic();
    const String& cmdTopic = _mqttService.getCmdTopic();

    if (topic == cmdTopic) {
        if (payload.startsWith("{")) {
            JsonDocument doc;
            DeserializationError error = deserializeJson(doc, payload);
            if (error) {
                Serial.printf("⚠️ Команда: некорректный JSON: %s\n", payload.c_str());
                return true;
            }

            String action = doc["action"].as<String>();
            String commandId = doc["id"].as<String>();
            action.trim();
            action.toUpperCase();

            if (action != "ON" && action != "OFF") {
                Serial.printf("⚠️ Команда: неизвестное действие '%s'\n", action.c_str());
                return true;
            }

            // Идемпотентность по commandId: повторная команда не меняет
            // состояние, но подтверждается.
            if (commandId.length() > 0 && commandId == _lastCommandId) {
                if (_mqttService.isDeviceMode()) {
                    publishStatus("command", commandId);
                }
                return true;
            }

            _lastCommandId = commandId;
            set(action == "ON", "command", commandId);
            return true;
        }

        // Совместимость со старым текстовым форматом.
        if (payload == "ON") {
            set(true, "command", "");
            return true;
        } else if (payload == "OFF") {
            set(false, "command", "");
            return true;
        }

        return true;
    }

    // Legacy retained-state применяем только вне нового режима.
    if (!_mqttService.isDeviceMode() && _awaitingRetained && topic == stateTopic) {
        _awaitingRetained = false;
        applyRetainedState(payload);
        return true;
    }

    return false;
}

void LedService::publishStatus(const String& reason, const String& commandId) {
    JsonDocument doc;
    doc["v"] = 1;
    doc["state"] = _led.getState() ? "ON" : "OFF";
    if (commandId.length() > 0) {
        doc["commandId"] = commandId;
    }
    doc["fw"] = FIRMWARE_VERSION;
    doc["reason"] = reason;

    String json;
    serializeJson(doc, json);
    _mqttService.publishStatus(json, true);
}

void LedService::applyRetainedState(const String& payload) {
    // Не публикуем обратно — иначе зациклимся.
    if (payload == "ON") {
        _led.setMode(LED_ON);
    } else if (payload == "OFF") {
        _led.setMode(LED_OFF);
    }
    Serial.printf("📥 Применено retained-состояние из MQTT: %s\n", payload.c_str());
}