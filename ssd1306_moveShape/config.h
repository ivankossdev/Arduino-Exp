#ifndef MOVESHAPE_CONFIG_H
#define MOVESHAPE_CONFIG_H

#include <Arduino.h>   // для int16_t, uint8_t

// Размеры дисплея
constexpr int SCREEN_WIDTH  = 128;
constexpr int SCREEN_HEIGHT = 64;

// Параметры подключения OLED
constexpr uint8_t OLED_SDA = 14;       // D5 (ESP8266)
constexpr uint8_t OLED_SCL = 12;       // D6 (ESP8266)
constexpr int OLED_RESET      = -1;
constexpr uint8_t SCREEN_ADDRESS = 0x3C;

constexpr int SIZE_SHAPE = 7;

// Двухцветный OLED: верхние 16 строк — жёлтая зона (информация),
// остальные 48 — синяя зона (движение фигуры).
constexpr int YELLOW_ZONE_HEIGHT = 16;

// Толщина рамки поля; фигура движется внутри неё.
constexpr int FIELD_BORDER = 1;

constexpr int16_t MIN_XPOS = FIELD_BORDER;
constexpr int16_t MAX_XPOS = SCREEN_WIDTH - SIZE_SHAPE - FIELD_BORDER;
constexpr int16_t MIN_YPOS = YELLOW_ZONE_HEIGHT + FIELD_BORDER;
constexpr int16_t MAX_YPOS = SCREEN_HEIGHT - SIZE_SHAPE - FIELD_BORDER;

// Новая цель движения (если targetX == -1 — движения нет)
extern int16_t targetX;
extern int16_t targetY;
constexpr int16_t STEP_SIZE = 2; // сколько пикселей за один loop()

// Ограничение частоты кадров анимации (~30 FPS)
constexpr uint32_t FRAME_INTERVAL_MS = 33;

#endif
