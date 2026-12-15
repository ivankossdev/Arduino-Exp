#!/usr/bin/env python3
"""Static checks for the matr_mini sketch.

The project has hardware and filesystem dependencies, so these tests validate
the data and wiring contracts that are easy to regress: font tables, glyph
mapping, config keys, form fields and route/auth structure.
"""

from pathlib import Path
import ast
import re
import sys

ROOT = Path(__file__).resolve().parents[1]

errors = []


def check(condition, message):
    if not condition:
        errors.append(message)


def read(name):
    return (ROOT / name).read_text(encoding="utf-8")


font_h = read("font.h")
font_cpp = read("font.cpp")
display_cpp = read("display.cpp")
config_h = read("config.h")
config_cpp = read("config.cpp")
page_cpp = read("page.cpp")
ino = read("matr_mini.ino")
storage_cpp = read("storage.cpp")
mem_h = read("MemHandler.h")
mem_cpp = read("MemHandler.cpp")

# --- Font tables -----------------------------------------------------------

declarations = set(
    re.findall(r"extern\s+const\s+uint8_t\s+(\w+)\[8\]\s+PROGMEM;", font_h)
)

glyphs = {}
for name, body in re.findall(
    r"const\s+uint8_t\s+(\w+)\[8\]\s+PROGMEM\s*=\s*\{([^}]*)\};", font_cpp, re.S
):
    values = [int(item.strip(), 0) for item in body.split(",") if item.strip()]
    glyphs[name] = values
    check(len(values) == 8, f"font {name}: expected 8 bytes, got {len(values)}")
    check(
        all(0 <= value <= 255 for value in values),
        f"font {name}: byte outside 0..255",
    )

check(
    declarations == set(glyphs),
    "font.h and font.cpp declare different glyph sets: "
    f"only header={sorted(declarations - set(glyphs))}, "
    f"only cpp={sorted(set(glyphs) - declarations)}",
)


def glyph_width(values):
    for shift in range(8):
        if any((value << shift) & 0x80 for value in values):
            return 8 - shift
    return 4


for name, values in glyphs.items():
    check(1 <= glyph_width(values) <= 5, f"font {name}: width outside 1..5")

# --- Display mappings ------------------------------------------------------

def function_body(source, signature):
    match = re.search(
        re.escape(signature) + r".*?\n\}\n", source, re.S
    )
    return match.group(0) if match else ""


ascii_body = function_body(
    display_cpp, "const uint8_t *Display::getAsciiArray(uint8_t ch) const {"
)
cyrillic_body = function_body(
    display_cpp, "const uint8_t *Display::getCyrillicArray(unsigned short ch) const {"
)

check(bool(ascii_body), "getAsciiArray not found in display.cpp")
check(bool(cyrillic_body), "getCyrillicArray not found in display.cpp")
check(
    re.search(r"default\s*:\s*return\s+s_0x3f;", ascii_body) is not None,
    "getAsciiArray has no '?' fallback",
)
check(
    re.search(r"default\s*:\s*return\s+s_0x3f;", cyrillic_body) is not None,
    "getCyrillicArray has no '?' fallback",
)

ascii_map = {}
for label, glyph in re.findall(
    r"case\s+('(?:\\.|[^'])+')\s*:\s*return\s+(\w+);", ascii_body
):
    try:
        char = ast.literal_eval(label)
    except (SyntaxError, ValueError):
        errors.append(f"cannot parse ASCII case label {label}")
        continue
    ascii_map[char] = glyph

cyrillic_map = {}
for raw, glyph in re.findall(
    r"case\s+(0x[0-9a-fA-F]+)\s*:\s*return\s+(\w+);", cyrillic_body
):
    cyrillic_map[int(raw, 16)] = glyph

printable = {chr(code) for code in range(0x20, 0x7F)}
missing_ascii = sorted(printable - set(ascii_map))
check(not missing_ascii, f"missing printable ASCII mappings: {missing_ascii}")

russian = "АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯабвгдеёжзийклмнопрстуфхцчшщъыьэюя"
missing_cyrillic = []
for char in russian:
    raw = (char.encode("utf-8")[0] << 8) | char.encode("utf-8")[1]
    if raw not in cyrillic_map:
        missing_cyrillic.append(char)
check(not missing_cyrillic, f"missing Russian glyphs: {''.join(missing_cyrillic)}")

extended_cyrillic = "ЄєІіЇїҐґЎўЈјЅѕЃѓЌќЍѝ"
missing_extended = []
for char in extended_cyrillic:
    encoded = char.encode("utf-8")
    raw = (encoded[0] << 8) | encoded[1]
    if raw not in cyrillic_map:
        missing_extended.append(char)
check(
    not missing_extended,
    f"missing extended Cyrillic glyphs: {''.join(missing_extended)}",
)

extended_body = function_body(
    display_cpp, "const uint8_t *Display::getExtendedGlyph(unsigned int codepoint) const {"
)
check(bool(extended_body), "getExtendedGlyph not found in display.cpp")
check(
    re.search(r"default\s*:\s*return\s+s_0x3f;", extended_body) is not None,
    "getExtendedGlyph has no '?' fallback",
)

extended_map = {}
for raw, glyph in re.findall(
    r"case\s+(0x[0-9a-fA-F]+)\s*:\s*return\s+(\w+);", extended_body
):
    extended_map[int(raw, 16)] = glyph

required_unicode = {
    0x00A0, 0x00AB, 0x00BB, 0x00B0,
    0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2026,
}
check(
    required_unicode <= set(extended_map),
    f"missing extended Unicode mappings: {sorted(required_unicode - set(extended_map))}",
)

for mapping_name, mapping in (
    ("ASCII", ascii_map),
    ("Cyrillic", cyrillic_map),
    ("Extended", extended_map),
):
    for char, glyph in mapping.items():
        check(glyph in glyphs, f"{mapping_name} mapping {char!r} uses unknown glyph {glyph}")

# --- Config file contract --------------------------------------------------

written_keys = set(
    re.findall(r'content \+= "([a-z_]+)=";', config_cpp)
)
load_part = config_cpp.split("bool Config::loadFile")[1].split(
    "bool Config::writeFile"
)[0]
read_keys = set(re.findall(r'key == "([a-z_]+)"', load_part))

check(written_keys == read_keys, "config keys written and read differ")
check("ota_pass" not in written_keys, "legacy OTA password is still persisted")
check("channel" in written_keys, "channel is not persisted")
check(
    {"sta_ssid", "sta_pass"} <= written_keys,
    "STA credentials are not persisted",
)
check("ArduinoOTA" not in ino, "ArduinoOTA is still referenced")
check("otaPassword()" not in config_h, "OTA password accessor remains")
check(
    "MDNS.begin(config.hostname())" in ino and "MDNS.update();" in ino,
    "mDNS initialization is missing after OTA removal",
)

# --- HTML forms and handlers ----------------------------------------------

index_match = re.search(
    r'PAGE_INDEX_HTML\[\] PROGMEM = R"==\((.*?)\)==";', page_cpp, re.S
)
config_match = re.search(
    r'PAGE_CONFIG_HTML\[\] PROGMEM = R"==\((.*?)\)==";', page_cpp, re.S
)
check(index_match is not None, "PAGE_INDEX_HTML not found")
check(config_match is not None, "PAGE_CONFIG_HTML not found")

if index_match and config_match:
    index_html = index_match.group(1)
    config_html = config_match.group(1)

    index_fields = set(re.findall(r'<input\b[^>]*\bname="([^"]+)"', index_html))
    config_fields = set(re.findall(r'<input\b[^>]*\bname="([^"]+)"', config_html))
    expected_config_fields = {
        "csrf",
        "ssid",
        "ap_password",
        "ap_password_confirm",
        "channel",
        "admin_password",
        "admin_password_confirm",
        "sta_ssid",
        "sta_password",
        "sta_password_confirm",
        "sta_open",
        "hostname",
        "ip",
        "gateway",
        "subnet",
    }

    check(
        index_fields == {"message", "csrf"},
        f"unexpected main form fields: {index_fields}",
    )
    check("{{CSRF}}" in index_html, "main form has no CSRF placeholder")
    check("{{MESSAGE}}" in index_html, "main form has no message value placeholder")
    check(
        "{{CURRENT_MESSAGE}}" in index_html,
        "main form has no current-message placeholder",
    )
    check(
        "{{SERVER_NOTICE}}" in index_html,
        "main form has no server notice placeholder",
    )
    check(
        'name="action" value="check"' in index_html,
        "main form has no no-JS length-check button",
    )
    check(
        'name="action" value="clear"' in index_html,
        "main form has no clear-message button",
    )
    check("{{CSRF}}" in config_html, "config form has no CSRF placeholder")
    check("{{CHANNEL}}" in config_html, "config form has no channel placeholder")
    check(
        "{{RECOVERY_NOTICE}}" in config_html,
        "config form has no recovery notice placeholder",
    )
    check("{{STASSID}}" in config_html, "config form has no STA SSID placeholder")
    check(
        "{{STAOPEN_CHECKED}}" in config_html,
        "config form has no STA open-state placeholder",
    )
    check(
        config_fields == expected_config_fields,
        f"unexpected config form fields: {config_fields}",
    )
    check('action="/postform/"' in index_html, "main form does not post to /postform/")
    check('action="/config"' in config_html, "config form does not post to /config")

    handler_args = set(re.findall(r'server\.hasArg\("([^"]+)"\)', ino))
    check(
        {"message", *expected_config_fields} <= handler_args,
        "one or more form fields are not read by handlers",
    )

# --- Routes, authentication and CSRF --------------------------------------

def ino_body(signature):
    match = re.search(re.escape(signature) + r".*?\n\}\n", ino, re.S)
    return match.group(0) if match else ""


root_body = ino_body("void handleRoot() {")
form_body = ino_body("void handleForm() {")
config_body = ino_body("void handleConfig() {")
portal_body = ino_body("void handlePortalPage() {")
redirect_body = ino_body("void sendPortalRedirect() {")

check(bool(root_body), "handleRoot not found")
check(bool(form_body), "handleForm not found")
check(bool(config_body), "handleConfig not found")
check(bool(portal_body), "handlePortalPage not found")
check(bool(redirect_body), "sendPortalRedirect not found")
check(
    "message.trim()" not in form_body,
    "form messages still strip leading/trailing spaces",
)

for name, body in (
    ("handleRoot", root_body),
    ("handleForm", form_body),
    ("handleConfig", config_body),
):
    check("requireAuthentication()" in body, f"{name} has no authentication check")

for name, body in (("handleForm", form_body), ("handleConfig", config_body)):
    check("hasValidCsrfRequest()" in body, f"{name} has no CSRF check")

check(
    "requireAuthentication()" not in portal_body,
    "public portal page must not require authentication",
)
check(
    "hasValidCsrfRequest()" not in portal_body,
    "public portal page must not require a CSRF cookie",
)
check("/portal" in redirect_body, "captive portal does not redirect to /portal")
check(
    'server.on("/portal", handlePortalPage);' in ino,
    "public portal route is not registered",
)
check(
    'server.on("/postform/", handleForm);' in ino
    and 'server.on("/config", handleConfig);' in ino,
    "protected routes are not registered",
)
check("RunString" not in ino and "12345678" not in ino, "old hardcoded AP credentials remain")

# --- LittleFS safety and EEPROM removal ------------------------------------

check(
    "setAutoFormat(false)" in storage_cpp,
    "LittleFS auto-format is not disabled",
)
check(
    'command == "format"' in storage_cpp,
    "LittleFS manual format command is missing",
)
check(
    "storageBegin();" in ino and "config.begin();" in ino
    and ino.index("storageBegin();") < ino.index("config.begin();"),
    "safe LittleFS mount is not run before config initialization",
)
check(
    "EEPROM" not in mem_h and "EEPROM" not in mem_cpp,
    "EEPROM dependency remains in MemHandler",
)
check(
    "migrateFromEeprom" not in mem_h and "migrateFromEeprom" not in mem_cpp,
    "EEPROM migration code remains in MemHandler",
)

# --- Password recovery mode ------------------------------------------------

check(
    "recoveryAccess" in config_body,
    "config handler has no recovery access check",
)
check(
    "WiFi.softAPIP()" in config_body,
    "recovery access is not restricted to AP clients",
)
check(
    "В режиме восстановления задайте новые пароли Wi-Fi и администратора" in config_body,
    "recovery mode does not require new AP/admin passwords",
)
check(
    "WiFi.softAP(recoverySsid.c_str(), nullptr" in ino
    and '"-RECOVERY"' in ino,
    "recovery mode does not open a separate unsecured AP",
)
check(
    "WiFi.softAP(config.ssid(), config.apPassword(), currentSoftApChannel())" in ino,
    "recovery mode does not restore the old AP password",
)
check(
    "pinMode(kRecoveryButtonPin, INPUT_PULLUP)" in ino
    and "updateRecoveryMode();" in ino,
    "physical recovery button is not configured",
)

if errors:
    print("FAILED:")
    for error in errors:
        print(f" - {error}")
    sys.exit(1)

print(f"OK: {len(glyphs)} glyphs, {len(ascii_map)} ASCII mappings, "
      f"{len(cyrillic_map)} Cyrillic mappings, config keys and routes verified")
