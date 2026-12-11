#pragma once
#include <Arduino.h>
#include <cstdint>
#include "Config.h"

class AnalogStick {
public:
  AnalogStick(uint8_t pinX, uint8_t pinY) : pinX_(pinX), pinY_(pinY) {}

  void calibrate() {
    analogReadResolution(12);
    analogSetPinAttenuation(pinX_, ADC_11db);
    analogSetPinAttenuation(pinY_, ADC_11db);
    centerX_ = sampleAverage(pinX_);
    centerY_ = sampleAverage(pinY_);
  }

  int8_t readX() const { return normalize(analogRead(pinX_), centerX_); }
  int8_t readY() const { return normalize(analogRead(pinY_), centerY_); }

private:
  uint8_t pinX_, pinY_;
  int centerX_ = 2048;
  int centerY_ = 2048;

  static int sampleAverage(uint8_t pin) {
    long sum = 0;
    for (int i = 0; i < 32; i++) {
      sum += analogRead(pin);
      delay(4);
    }
    return sum / 32;
  }

  static int8_t normalize(int raw, int center) {
    int v = (raw >= center)
      ? map(raw, center, 4095, 0, 127)
      : map(raw, 0, center, -127, 0);
    v = constrain(v, -127, 127);
    return (abs(v) < Config::DEADZONE) ? 0 : static_cast<int8_t>(v);
  }
};