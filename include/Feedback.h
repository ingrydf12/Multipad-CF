#pragma once
#include <Arduino.h>
#include <cstdint>
#include "Config.h"

class Feedback
{
public:
    void begin()
    {
        pinMode(Config::PIN_MODE_LED, OUTPUT);
        pinMode(Config::PIN_BUZZER, OUTPUT);
        digitalWrite(Config::PIN_MODE_LED, LOW);
        noTone(Config::PIN_BUZZER);
    }

    void setModeIndicator(char mode)
    {
        // basicamente -> se aceso (mouse), apagado é gamepad
        digitalWrite(Config::PIN_MODE_LED, mode == 'M' ? HIGH : LOW);

        if (mode == 'G')
        {
            beep(1200, 60);
        }
        else
        {
            beep(1600, 50);
            delay(40);
            beep(2000, 50);
        }
    }

    void onBleConnected()
    {
        beep(1400, 50);
        delay(30);
        beep(2100, 80);
    }

    void onBleDisconnected()
    {
        beep(900, 120);
    }

private:
    static void beep(uint16_t freqHz, uint16_t durationMs)
    {
        tone(Config::PIN_BUZZER, freqHz, durationMs);
        delay(durationMs);
        noTone(Config::PIN_BUZZER);
    }
};