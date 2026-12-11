#pragma once
#include <Arduino.h>
#include <cstdint>
#include <cstddef>

namespace Config {
  // Display OLED SSD1306 (I2C)
  constexpr uint8_t OLED_W    = 128;
  constexpr uint8_t OLED_H    = 64;
  constexpr uint8_t OLED_ADDR = 0x3C;
  constexpr uint8_t PIN_SDA   = 21;
  constexpr uint8_t PIN_SCL   = 22;

  // joystick esq. (cursor) — ADC1
  constexpr uint8_t PIN_AXIS1_X = 34;
  constexpr uint8_t PIN_AXIS1_Y = 35;

  // joystick dir. (scroll) — ADC1
  constexpr uint8_t PIN_AXIS2_X = 32;
  constexpr uint8_t PIN_AXIS2_Y = 33;

  constexpr uint8_t PIN_MODE_BTN  = 25;
  constexpr uint8_t ACTION_PINS[] = {18, 19, 16, 17};
  constexpr size_t  ACTION_COUNT  = sizeof(ACTION_PINS) / sizeof(ACTION_PINS[0]);

  // led e buzzer
  constexpr uint8_t PIN_MODE_LED = 2;
  constexpr uint8_t PIN_BUZZER   = 13;

// calibracao e segurança do circuito
  constexpr int8_t   DEADZONE         = 15;
  constexpr uint32_t DEBOUNCE_MS      = 200;
  constexpr uint32_t OLED_INTERVAL_MS = 100;
  constexpr uint32_t LOOP_DELAY_MS    = 15;
}