# ESP32 Wi-Fi Manager с MQTT, OLED и веб-интерфейсом

## Описание

Прошивка для ESP32-C3: управление Wi-Fi, MQTT, светодиодом и OLED-дисплеем через веб-интерфейс. Модульная архитектура с разделением ответственности по сервисам.

---

## Возможности

- **Wi-Fi**: сканирование сетей, подключение, хранение нескольких SSID/паролей, автоподключение при старте.
- **Режим AP**: если сохранённых сетей нет или автоподключение не удалось — устройство поднимает точку доступа для настройки.
- **Веб-интерфейс**:
  - AP-режим: страница настройки (сканирование, подключение, сохранённые сети, MQTT).
  - Клиентский режим: страница управления (статус, светодиод, MQTT).
- **MQTT**: подключение к брокеру, подписка на командный топик, публикация состояния, синхронизация с retained-значением при (пере)подключении.
- **OLED-дисплей**: отображение режима (AP/клиент), Wi-Fi, MQTT, состояния светодиода.
- **Светодиод**: локальное управление (веб) и удалённое (MQTT), с публикацией состояния на брокер.

---

## Архитектура

### Слои

```
┌────────────────────────────────────────────────────────┐
│  esp32_c3_WiFi_Manager_WebPage.ino   (точка входа)     │
│      AppState, WebService                              │
└────────────────────────────────────────────────────────┘
                        │
        ┌───────────────┼───────────────┐
        ▼               ▼               ▼
   WebService     DisplayService    (AppState)
        │               │               │
        └───────┬───────┴───────┬───────┘
                ▼               ▼
          LedService       StatusBuilder
                │
                ▼
        ┌───────┴────────┬────────────┐
        ▼                ▼            ▼
   WiFiService      MqttService   StateManager
        │                │
        ├─ WiFiManager   ├─ MqttManager
        └─ WiFiCredentials └─ MqttCredentials
                              │
                              └─ LedManager (через LedService)
```

### Ключевые принципы

- **AppState** — композиционный корень. Владеет сервисами, роутит MQTT-сообщения и предоставляет API для `WebService`/`DisplayService`. Логики минимум.
- **Сервисы** (`WiFiService`, `MqttService`, `LedService`) — обёртки над низкоуровневыми менеджерами и хранилищами.
- **Менеджеры** (`WiFiManager`, `MqttManager`, `LedManager`) — низкоуровневая работа с железом/библиотеками.
- **Хранилища** (`WiFiCredentials`, `MqttCredentials`) — персистентность через `Preferences` в JSON.
- **StateManager** — единая машина состояний приложения, уведомляет подписчиков через колбэк.

---

## Структура проекта

```
ESP32-C3_WiFi_Manager/
├── esp32_c3_WiFi_Manager_WebPage.ino   # setup() и loop()
│
├── AppState.h / .cpp                   # композиционный корень + MQTT-роутер
├── StateManager.h / .cpp               # машина состояний + колбэк на изменение
│
├── WiFiManager.h / .cpp                # низкоуровневые Wi-Fi операции
├── WiFiCredentials.h / .cpp            # хранение SSID/паролей
├── WiFiService.h / .cpp                # сервис Wi-Fi (фасад)
│
├── MqttManager.h / .cpp                # обёртка PubSubClient
├── MqttCredentials.h / .cpp            # хранение MQTT-настроек
├── MqttService.h / .cpp                # сервис MQTT (фасад)
│
├── LedManager.h / .cpp                 # низкоуровневое управление светодиодом
├── LedService.h / .cpp                 # сервис светодиода (MQTT-интеграция)
│
├── DisplayService.h / .cpp             # OLED-дисплей
│
├── WebService.h / .cpp                 # HTTP-сервер, страницы, REST-роуты
├── StatusBuilder.h / .cpp              # сборка JSON/текстового статуса
│
└── README.md
```

---

## Как это работает

### Запуск (`setup`)

1. Инициализируется светодиод (`AppState::beginLed(10, false)`).
2. Инициализируется OLED (`DisplayService::begin`).
3. Проверяется наличие сохранённых Wi-Fi сетей:
   - **нет** → сразу AP-режим (`WebService::begin(true)`);
   - **есть** → `AppState::begin()` запускает автоподключение, ждём до 10 с:
     - успех → `WebService::begin(false)` (клиентский режим);
     - неудача → AP-режим.
4. `AppState::beginMqtt()` — попытка подключения к брокеру с сохранёнными настройками.

### Цикл (`loop`)

1. `AppState::update()` — обновляет светодиод (мигание + retained-таймаут), MQTT-клиент и дисплей.
2. `WebService::handleClient()` — обработка HTTP-запросов.
3. `AppState::getDisplayService().update()` — периодическое обновление дисплея.

### MQTT-логика

**Исходящие сообщения (публикация состояния):**
- при локальном изменении светодиода (`LedService::set` → `publishState`);
- при команде из MQTT (`ON`/`OFF` в cmd-топик → `publishState`);
- при (пере)подключении, если retained не пришёл за таймаут (1.5 с).

**Входящие сообщения (роутинг):**
- `MqttManager` → `MqttService::handleMessage` → `AppState::handleMqttMessage` → `LedService::handleMqttMessage`.
- Если сообщение из state-топика и мы ждём retained — применяется к лампе без публикации.
- Если из cmd-топика и payload `ON`/`OFF` — команда применяется и публикуется подтверждение.

**Синхронизация с retained-состоянием:**
1. При (пере)подключении `MqttManager` вызывает `onConnected`-колбэк.
2. `LedService::onMqttConnected` подписывается на state-топик и ставит флаг ожидания.
3. Если retained пришёл → применяется к лампе.
4. Если нет за 1.5 с → публикуется текущее состояние (первый запуск, пустой топик).
5. **На реконнекте источник истины — брокер.** Если локальные изменения не успели уйти в брокер, они будут откатаны к retained.

---

## Классы — краткое описание

### Ядро

| Класс | Назначение |
|-------|-----------|
| `AppState` | Композиционный корень. Владеет всеми сервисами, роутит MQTT-сообщения, предоставляет API для `WebService` и `DisplayService`. |
| `StateManager` | Машина состояний (`IDLE`, `SCANNING`, `CONNECTING`, `CONNECTED`, `AP_MODE`, `ERROR`). Уведомляет через колбэк. |
| `StatusBuilder` | Собирает JSON-статус (`ArduinoJson`) и текстовую строку для `/status` и Serial-логов. |

### Wi-Fi

| Класс | Назначение |
|-------|-----------|
| `WiFiManager` | Низкоуровневые операции: `scan`, `connectToNetwork`, `getEncryptionType`. |
| `WiFiCredentials` | Хранение SSID/паролей в `Preferences` (JSON). Миграция из старого текстового формата. |
| `WiFiService` | Фасад: сканирование, подключение, сохранение/удаление сетей, автоподключение. |

### MQTT

| Класс | Назначение |
|-------|-----------|
| `MqttManager` | Обёртка `PubSubClient`: connect/reconnect с backoff, publish, subscribe, static callbacks. |
| `MqttCredentials` | Хранение MQTT-настроек (server/port/user/password/cmdTopic/stateTopic) в JSON. |
| `MqttService` | Фасад: держит `MqttManager` + `MqttCredentials`, предоставляет колбэки `onConnected` и `onMessage`. |

### Периферия

| Класс | Назначение |
|-------|-----------|
| `LedManager` | Низкоуровневое управление светодиодом: режимы OFF/ON/BLINK_*, учёт `activeLow`. |
| `LedService` | Управление лампой: `set`/`isOn`, публикация состояния, retained-синхронизация. |
| `DisplayService` | OLED SSD1306. Экраны для AP/клиента/сканирования/ошибки, обновление по таймеру и на смену состояния. |

### Веб

| Класс | Назначение |
|-------|-----------|
| `WebService` | HTTP-сервер на порту 80. Отдаёт страницы (AP/клиент) и REST-роуты. HTML встроен в PROGMEM. |

---

## Веб-интерфейс: маршруты

| Метод | Путь | Назначение |
|-------|------|-----------|
| GET | `/` | HTML-страница (AP или клиент — в зависимости от режима) |
| GET | `/scan` | Сканирование Wi-Fi, возвращает JSON массив сетей |
| POST | `/connect` | Подключение к сети (`{ssid, password}`), сохранение и перезагрузка |
| GET | `/saved` | Список сохранённых SSID |
| POST | `/delete` | Удаление сохранённой сети (`{index}`) |
| GET | `/status` | JSON-статус (Wi-Fi, IP, RSSI, MQTT, LED, state) |
| POST | `/led` | Управление светодиодом (`{state: "ON"/"OFF"}`) |
| GET | `/mqtt` | Текущие MQTT-настройки |
| POST | `/mqtt` | Сохранение MQTT-настроек, переподключение |
| POST | `/reset` | Удаление всех Wi-Fi и MQTT настроек, перезагрузка |
| POST | `/reboot` | Перезагрузка устройства |

---

## Формат JSON-статуса (`/status`)

```json
{
  "connected": true,
  "ssid": "MyWiFi",
  "ip": "192.168.0.42",
  "rssi": -58,
  "led": true,
  "mqtt": true,
  "state": "CONNECTED"
}
```

---

## Настройки по умолчанию

| Параметр | Значение | Где меняется |
|----------|----------|--------------|
| Пин светодиода | 10 | `esp32_c3_WiFi_Manager_WebPage.ino`, `beginLed(10, false)` |
| `activeLow` | `false` | там же |
| AP SSID | `ESP32-Setup` | `WebService::begin` |
| AP пароль | `12345678` | `WebService::begin` |
| Порт веб-сервера | 80 | `WebService` конструктор |
| Порт MQTT по умолчанию | 1883 | `MqttCredentials` конструктор |
| Интервал обновления дисплея | 2000 мс | `DisplayService` конструктор |
| Таймаут ожидания retained | 1500 мс | `LedService::_retainedTimeout` |

---

## Библиотеки

- `WiFi` (ESP32 core)
- `WebServer` (ESP32 core)
- `Preferences` (ESP32 core)
- `Wire` (ESP32 core)
- `PubSubClient`
- `ArduinoJson`
- `Adafruit_GFX`
- `Adafruit_SSD1306`

---


## Новый MQTT-контракт (DeviceKey)

Если в настройках MQTT задан `DeviceKey`, прошивка работает по новой схеме:

| Назначение | Топик | Payload | Retain |
|---|---|---|---|
| Команда | `devices/{DeviceKey}/command` | JSON `{v,id,action,ts}` | нет |
| Статус | `devices/{DeviceKey}/status` | JSON `{v,state,commandId,fw,reason}` | да |
| Online | `devices/{DeviceKey}/online` | `online` / `offline` | да |
| Heartbeat | `devices/{DeviceKey}/heartbeat` | `{"v":1}` раз в 30 с | нет |

- MQTT client ID **равен `DeviceKey`** — это требуется для ACL `pattern devices/%c/...`.
- LWT: `offline` retained в `online`-топик; после подключения публикуется `online`.
- Команда содержит `id`; устройство возвращает его в `commandId` статуса. Повторная команда с тем же `id` не меняет состояние, но подтверждается.
- В новом режиме устройство **не подписывается** на свой status и не восстанавливает из него состояние: источник истины — само устройство.
- Если `DeviceKey` пуст, сохраняется legacy-поведение (`home/lamp/*`, случайный client ID, retained-синхронизация).

### Provisioning

1. В приложении создайте устройство и скопируйте `DeviceKey`.
2. В веб-интерфейсе ESP32 задайте MQTT server/port/user/password и `DeviceKey`.
3. Сохраните и перезагрузите.
4. В админке `/Devices` устройство должно стать online, а команды — подтверждаться.

Legacy-поля `cmdTopic`/`stateTopic` в веб-интерфейсе оставлены для старых установок; при заданном `DeviceKey` они игнорируются.

## Известные ограничения

- **Блокирующее подключение к Wi-Fi.** `WiFiManager::connectToNetwork` держит `loop` до 10 с, на это время MQTT, веб и дисплей не обновляются.
- **Блокирующее сканирование.** В AP-режиме (`WIFI_AP_STA`) веб-клиент может подвиснуть на время скана.
- **Статические колбэки в `MqttManager`.** Второй экземпляр перетрёт первый. В проекте экземпляр один.
- **MQTT publish — QoS 0.** `PubSubClient` не умеет публиковать QoS 1: status/online/heartbeat уходят QoS 0. Команды принимаются с QoS 1, LWT — QoS 1.
- **Legacy-режим без LWT/availability.** В новом режиме (задан `DeviceKey`) используются `online`/LWT и heartbeat.
- **Нет аутентификации веб-интерфейса.** Любой в локальной сети может управлять устройством и менять MQTT-настройки.
- **Пароль MQTT хранится в открытом виде** в `Preferences` и отдаётся в `GET /mqtt`.
- **Пароль AP захардкожен** (`12345678`).
- **Нет OTA-обновления.**
- **JSON в `/saved`** собирается конкатенацией строк — SSID со спецсимволами может сломать ответ (в `/status` уже используется `ArduinoJson`).

---

## Планы по развитию

- Неблокирующее подключение Wi-Fi и сканирование (машина состояний вместо `delay`).
- Переподключение при потере Wi-Fi после успешного коннекта.
- Per-device MQTT-credentials и TLS.
- Аутентификация веб-интерфейса и генерация пароля AP.
- Сборка JSON через `ArduinoJson` во всех эндпоинтах.
- OTA-обновление.
- Unit-тесты на парсинг/сериализацию `WiFiCredentials`/`MqttCredentials`.

---

## Разработка

### Сборка

Проект для Arduino IDE. Открой `.ino`-файл — остальные `.h`/`.cpp` подхватятся автоматически из папки.

### Отладка

`Serial.begin(115200)` включён в `.ino` для отладки. Уровень логирования — прямой `Serial.printf` в модулях.

### Порядок инициализации `AppState`

Важно: порядок объявления членов в `AppState.h` и порядок их инициализации в списке конструктора `AppState.cpp` **должны совпадать**. Иначе `LedService` получит ссылку на ещё не сконструированный `MqttService`. Текущий порядок:

```
_stateManager → _wifiService → _mqttService →
_ledService → _displayService → _statusBuilder
```

---

## Сценарии для регресс-тестов

После правок в MQTT/LED-логике проверяй:

1. **Первый запуск, брокер пуст.** Лампа `OFF`, через ~1.5 с публикуется retained `OFF`.
2. **Перезагрузка, retained `ON`.** Лампа включается, ничего не публикуется.
3. **Перезагрузка, retained `OFF`.** Лампа остаётся `OFF`.
4. **Обрыв + retained `ON`.** После реконнекта лампа остаётся `ON`.
5. **Обрыв, лампа включена локально, retained `OFF`.** После реконнекта лампа возвращается к `OFF` (брокер = источник истины на реконнекте).
6. **Веб-команда при живом MQTT.** В retained-топике обновляется состояние.
7. **Новый режим, DeviceKey задан.** Client ID = DeviceKey, появляются `devices/{key}/online` и `.../heartbeat`.
8. **Команда из приложения.** Устройство меняет состояние и публикует status с тем же `commandId`.
9. **Потеря питания.** Брокер публикует LWT `offline`, после включения — `online` и status.
10. **Повторная команда с тем же `id`.** Состояние не меняется, status подтверждается.