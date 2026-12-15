#include "page.h"

const char PAGE_INDEX_HTML[] PROGMEM = R"==(
        <!DOCTYPE html>
<html lang="ru">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Send String</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }

        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, #1e3c72 0%, #2a5298 100%);
            min-height: 100vh;
            display: flex;
            justify-content: center;
            align-items: center;
            padding: 20px;
        }

        .form-container {
            background: rgba(255, 255, 255, 0.97);
            backdrop-filter: blur(10px);
            padding: 40px 35px;
            border-radius: 20px;
            box-shadow: 0 20px 40px rgba(0, 0, 0, 0.4), 0 5px 15px rgba(0, 0, 0, 0.3);
            width: 100%;
            max-width: 450px;
            transition: transform 0.3s ease, box-shadow 0.3s ease;
        }

        .form-container:hover {
            transform: translateY(-5px);
            box-shadow: 0 25px 50px rgba(0, 0, 0, 0.5);
        }

        h2 {
            text-align: center;
            margin-bottom: 20px;
            color: #1e3c72;
            font-size: 2rem;
            font-weight: 600;
            letter-spacing: 1px;
            display: flex;
            align-items: center;
            justify-content: center;
            gap: 10px;
        }

        .greeting-text {
            text-align: center;
            color: #2a5298;
            margin-bottom: 25px;
            font-size: 1.1rem;
            font-weight: 300;
            border-bottom: 1px solid #d0d0d0;
            padding-bottom: 15px;
        }

        .current-box {
            background: #f5f7fa;
            border: 1px solid #e0e0e0;
            border-radius: 10px;
            padding: 12px 16px;
            margin-bottom: 20px;
            word-break: break-word;
        }

        .current-label {
            color: #666;
            font-size: 0.85rem;
            margin-bottom: 6px;
        }

        .current-value {
            color: #1e3c72;
            font-weight: 600;
        }

        .action-form {
            display: flex;
            flex-direction: column;
            gap: 20px;
        }

        .input-group {
            position: relative;
        }

        .input-group .field-icon {
            position: absolute;
            left: 15px;
            top: 50%;
            transform: translateY(-50%);
            font-size: 1.3rem;
            color: #1e3c72;
            width: 24px;
            text-align: center;
            pointer-events: none;
        }

        /* Стили для поля ввода */
        .input-field {
            width: 100%;
            padding: 15px 20px 15px 50px;
            border: 2px solid #e0e0e0;
            border-radius: 50px;
            font-size: 1rem;
            transition: all 0.3s;
            outline: none;
            background: #f5f7fa;
            color: #333;
        }

        .input-field:focus {
            border-color: #1e3c72;
            box-shadow: 0 0 0 4px rgba(30, 60, 114, 0.2);
            background: #ffffff;
        }

        .input-field::placeholder {
            color: #999;
            font-style: italic;
        }

        .submit-btn {
            background: linear-gradient(45deg, #1e3c72, #2a5298);
            color: white;
            border: none;
            padding: 15px 30px;
            border-radius: 50px;
            font-size: 1.1rem;
            font-weight: 600;
            cursor: pointer;
            transition: all 0.3s;
            box-shadow: 0 4px 15px rgba(30, 60, 114, 0.4);
            text-transform: uppercase;
            letter-spacing: 1px;
            display: flex;
            align-items: center;
            justify-content: center;
            gap: 10px;
        }

        .submit-btn:hover {
            background: linear-gradient(45deg, #163258, #1e3c72);
            box-shadow: 0 6px 20px rgba(30, 60, 114, 0.6);
            transform: scale(1.02);
        }

        .submit-btn:active {
            transform: scale(0.98);
        }

        .secondary-btn {
            background: linear-gradient(45deg, #4b6cb7, #2a5298);
            font-size: 0.95rem;
            padding: 12px 20px;
        }

        .secondary-btn:hover {
            background: linear-gradient(45deg, #3a5795, #1e3c72);
        }

        .clear-form {
            margin-top: 15px;
        }

        .clear-form .submit-btn {
            width: 100%;
        }

        .hint {
            text-align: center;
            color: #555;
            font-size: 0.9rem;
            margin-top: 15px;
        }

        #serverNotice:empty {
            display: none;
        }

        @media (max-width: 480px) {
            .form-container {
                padding: 30px 20px;
            }
            h2 {
                font-size: 1.8rem;
            }
        }
    </style>
</head>
<body>
    <div class="form-container">
        <h2>⚙️ Action</h2>
        <div class="greeting-text">Введите строку для отправки</div>

        <div class="current-box">
            <div class="current-label">Текущее сообщение</div>
            <div class="current-value">{{CURRENT_MESSAGE}}</div>
        </div>

        <form class="action-form" id="sendForm" action="/postform/" method="post">
            <input type="hidden" name="csrf" value="{{CSRF}}">
            <div class="input-group">
                <span class="field-icon">📝</span>
                <input type="text" name="message" id="inputData" class="input-field"
                       value="{{MESSAGE}}" placeholder="Введите сообщение" required>
            </div>
            <button type="submit" class="submit-btn">
                <span>📨</span> Send
            </button>
            <button type="submit" name="action" value="check" class="submit-btn secondary-btn">
                Проверить длину
            </button>
            <div class="hint">
                Нажмите «Send», чтобы отправить данные. Максимум 511 байт (русская буква — 2 байта).
                <span id="byteCounter" style="display: none"><span id="byteCount">0</span> / 511 байт</span>
            </div>
            <div class="hint" id="serverNotice">{{SERVER_NOTICE}}</div>
            <noscript>
                <div class="hint">JavaScript отключён: нажмите «Проверить длину» для подсчёта на сервере.</div>
            </noscript>
        </form>

        <form class="clear-form" action="/postform/" method="post">
            <input type="hidden" name="csrf" value="{{CSRF}}">
            <button type="submit" name="action" value="clear" class="submit-btn secondary-btn">
                Очистить сообщение
            </button>
        </form>
        <div class="hint"><a href="/config" style="color: #1e3c72;">Настройки устройства</a></div>
    </div>
    <script>
        (function () {
            var form = document.getElementById('sendForm');
            var input = document.getElementById('inputData');
            var counter = document.getElementById('byteCount');
            var counterWrap = document.getElementById('byteCounter');

            function utf8Length(value) {
                var bytes = 0;
                for (var i = 0; i < value.length; i++) {
                    var code = value.charCodeAt(i);
                    if (code < 0x80) {
                        bytes += 1;
                    } else if (code < 0x800) {
                        bytes += 2;
                    } else if (code >= 0xD800 && code <= 0xDBFF && i + 1 < value.length &&
                               value.charCodeAt(i + 1) >= 0xDC00 && value.charCodeAt(i + 1) <= 0xDFFF) {
                        bytes += 4;
                        i++;
                    } else {
                        bytes += 3;
                    }
                }
                return bytes;
            }

            function updateCounter() {
                counter.textContent = utf8Length(input.value);
            }

            counterWrap.style.display = 'inline';
            form.addEventListener('submit', function (event) {
                if (utf8Length(input.value) > 511) {
                    event.preventDefault();
                    input.setCustomValidity('Слишком длинное сообщение: максимум 511 байт');
                    input.reportValidity();
                }
            });
            input.addEventListener('input', function () {
                input.setCustomValidity('');
                updateCounter();
            });
            updateCounter();
        })();
    </script>
</body>
</html>
    )==";

const char PAGE_CONFIG_HTML[] PROGMEM = R"==(
<!DOCTYPE html>
<html lang="ru">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Настройки</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, #1e3c72 0%, #2a5298 100%);
            min-height: 100vh;
            display: flex;
            justify-content: center;
            align-items: center;
            padding: 20px;
        }
        .box {
            background: rgba(255, 255, 255, 0.97);
            padding: 30px;
            border-radius: 20px;
            width: 100%;
            max-width: 520px;
            box-shadow: 0 20px 40px rgba(0, 0, 0, 0.4);
        }
        h2 {
            color: #1e3c72;
            text-align: center;
            margin-bottom: 8px;
        }
        .note {
            color: #555;
            font-size: 0.9rem;
            text-align: center;
            margin-bottom: 15px;
        }
        .recovery-note {
            background: #fff3cd;
            border: 1px solid #ffeeba;
            border-radius: 8px;
            color: #856404;
            font-size: 0.9rem;
            line-height: 1.4;
            margin-bottom: 15px;
            padding: 10px 12px;
        }
        label {
            display: block;
            color: #1e3c72;
            font-weight: 600;
            font-size: 0.9rem;
            margin: 12px 0 5px;
        }
        input {
            width: 100%;
            padding: 11px 14px;
            border: 2px solid #e0e0e0;
            border-radius: 10px;
            font-size: 1rem;
            outline: none;
            background: #f5f7fa;
        }
        input:focus {
            border-color: #1e3c72;
            background: #fff;
        }
        input[type="checkbox"] {
            width: auto;
            margin: 0;
        }
        label.check {
            display: flex;
            align-items: center;
            gap: 8px;
            font-weight: 400;
        }
        button {
            width: 100%;
            margin-top: 20px;
            padding: 13px;
            border: none;
            border-radius: 10px;
            background: linear-gradient(45deg, #1e3c72, #2a5298);
            color: #fff;
            font-size: 1rem;
            font-weight: 600;
            cursor: pointer;
        }
        .hint {
            color: #555;
            font-size: 0.85rem;
            margin-top: 8px;
        }
        .links {
            margin-top: 18px;
            text-align: center;
        }
        .links a {
            color: #1e3c72;
            text-decoration: none;
        }
    </style>
</head>
<body>
    <div class="box">
        <h2>Настройки устройства</h2>
        <p class="note">Логин веб-интерфейса: <strong>admin</strong>. OTA использует отдельный пароль.</p>
        {{RECOVERY_NOTICE}}
        <form method="post" action="/config">
            <input type="hidden" name="csrf" value="{{CSRF}}">
            <label for="ssid">Имя Wi-Fi сети (AP SSID)</label>
            <input type="text" id="ssid" name="ssid" value="{{SSID}}" maxlength="32" required>

            <label for="ap_password">Новый пароль Wi-Fi (пусто — не менять)</label>
            <input type="password" id="ap_password" name="ap_password" autocomplete="new-password" minlength="8" maxlength="63">
            <label for="ap_password_confirm">Повторите пароль Wi-Fi (пусто — не менять)</label>
            <input type="password" id="ap_password_confirm" name="ap_password_confirm" autocomplete="new-password" minlength="8" maxlength="63">

            <label for="channel">Канал Wi-Fi точки доступа (1–13)</label>
            <input type="number" id="channel" name="channel" min="1" max="13" value="{{CHANNEL}}" required>

            <label for="admin_password">Новый пароль администратора (пусто — не менять)</label>
            <input type="password" id="admin_password" name="admin_password" autocomplete="new-password" minlength="8" maxlength="63">
            <label for="admin_password_confirm">Повторите пароль администратора (пусто — не менять)</label>
            <input type="password" id="admin_password_confirm" name="admin_password_confirm" autocomplete="new-password" minlength="8" maxlength="63">

            <label for="ota_password">Новый пароль OTA (пусто — не менять)</label>
            <input type="password" id="ota_password" name="ota_password" autocomplete="new-password" minlength="8" maxlength="63">
            <label for="ota_password_confirm">Повторите пароль OTA (пусто — не менять)</label>
            <input type="password" id="ota_password_confirm" name="ota_password_confirm" autocomplete="new-password" minlength="8" maxlength="63">

            <label for="sta_ssid">SSID домашней Wi-Fi (пусто — STA выключен)</label>
            <input type="text" id="sta_ssid" name="sta_ssid" value="{{STASSID}}" maxlength="32">

            <label for="sta_password">Пароль домашней Wi-Fi (пусто — не менять)</label>
            <input type="password" id="sta_password" name="sta_password" autocomplete="new-password" minlength="8" maxlength="63">
            <label for="sta_password_confirm">Повторите пароль домашней Wi-Fi (пусто — не менять)</label>
            <input type="password" id="sta_password_confirm" name="sta_password_confirm" autocomplete="new-password" minlength="8" maxlength="63">

            <label class="check" for="sta_open">
                <input type="checkbox" id="sta_open" name="sta_open" value="1" {{STAOPEN_CHECKED}}>
                Открытая сеть (очистить пароль STA)
            </label>

            <label for="hostname">Имя хоста (mDNS)</label>
            <input type="text" id="hostname" name="hostname" value="{{HOSTNAME}}" maxlength="32" required>

            <label for="ip">IP-адрес точки доступа</label>
            <input type="text" id="ip" name="ip" value="{{IP}}" required>

            <label for="gateway">Шлюз</label>
            <input type="text" id="gateway" name="gateway" value="{{GATEWAY}}" required>

            <label for="subnet">Маска подсети</label>
            <input type="text" id="subnet" name="subnet" value="{{SUBNET}}" required>

            <div class="hint">
                После сохранения устройство перезагрузится. При смене SSID, пароля Wi-Fi или IP
                текущее подключение к точке доступа прервётся. В режиме STA устройство остаётся
                точкой доступа, а адрес STA получает по DHCP.
            </div>
            <button type="submit">Сохранить</button>
        </form>
        <div class="links"><a href="/portal">← Вернуться к форме</a></div>
    </div>
</body>
</html>
    )==";
