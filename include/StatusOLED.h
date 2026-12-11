#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <cstdint>
#include "Config.h"

class StatusOLED
{
public:
  StatusOLED() : oled_(Config::OLED_W, Config::OLED_H, &Wire, -1) {}

  bool begin()
  {
    Wire.begin(Config::PIN_SDA, Config::PIN_SCL);
    Wire.setClock(400000);
    return oled_.begin(SSD1306_SWITCHCAPVCC, Config::OLED_ADDR);
  }

  void render(char mode, bool bleOk, int8_t x1, int8_t y1, int8_t x2, int8_t y2)
  {
    if (millis() - lastDraw_ < Config::OLED_INTERVAL_MS)
      return;
    lastDraw_ = millis();

    oled_.clearDisplay();
    oled_.fillRect(0, 0, Config::OLED_W, 14, SSD1306_WHITE);
    oled_.setTextSize(1);
    oled_.setTextColor(SSD1306_BLACK);
    oled_.setCursor(4, 3);
    oled_.print("MULTIPAD DUAL-MODE");

    oled_.setTextColor(SSD1306_WHITE);
    oled_.setCursor(0, 18);
    oled_.print(mode == 'M' ? "M: MOUSE" : "G: GAMEPAD");
    oled_.setCursor(84, 18);
    oled_.print(bleOk ? "BLE:OK" : "BLE:--");

    oled_.setCursor(0, 34);
    oled_.printf("X1:%4d", x1);
    oled_.setCursor(66, 34);
    oled_.printf("X2:%4d", x2);

    oled_.setCursor(0, 48);
    oled_.printf("Y1:%4d", y1);
    oled_.setCursor(66, 48);
    oled_.printf("Y2:%4d", y2);

    oled_.display();
  }

private:
  Adafruit_SSD1306 oled_;
  uint32_t lastDraw_ = 0;
};