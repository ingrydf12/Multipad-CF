#include <Arduino.h>
#include "Config.h"
#include "AnalogStick.h"
#include "StatusOLED.h"
#include "Feedback.h"
#include "MultipadBLE.h"

MultipadBLE ble;
AnalogStick stick1(Config::PIN_AXIS1_X, Config::PIN_AXIS1_Y);
AnalogStick stick2(Config::PIN_AXIS2_X, Config::PIN_AXIS2_Y);
StatusOLED screen;
Feedback feedback;

char currentMode = 'G';
bool lastBleState = false;

void setMode(char next)
{
  if (next == currentMode || (next != 'G' && next != 'M'))
    return;
  currentMode = next;
  ble.releaseAll();
  feedback.setModeIndicator(currentMode);
}

uint8_t readActionButtons()
{
  uint8_t mask = 0;
  for (size_t i = 0; i < Config::ACTION_COUNT; i++)
  {
    if (digitalRead(Config::ACTION_PINS[i]) == LOW)
      mask |= (1 << i);
  }
  return mask;
}

void checkModeInput()
{
  if (Serial.available())
    setMode(toupper(Serial.read()));

  static bool lastState = HIGH;
  static uint32_t lastDebounce = 0;
  bool state = digitalRead(Config::PIN_MODE_BTN);

  if (lastState == HIGH && state == LOW && millis() - lastDebounce > Config::DEBOUNCE_MS)
  {
    setMode(currentMode == 'G' ? 'M' : 'G');
    lastDebounce = millis();
  }
  lastState = state;
}

void setup()
{
  Serial.begin(115200);
  pinMode(Config::PIN_MODE_BTN, INPUT_PULLUP);
  for (uint8_t pin : Config::ACTION_PINS)
    pinMode(pin, INPUT_PULLUP);

  feedback.begin();

  if (!screen.begin())
  {
    Serial.println(F("Falha ao iniciar o OLED."));
    for (;;)
      ;
  }

  stick1.calibrate();
  stick2.calibrate();
  ble.begin("Multipad", "Maker");
  feedback.setModeIndicator(currentMode);
}

void loop()
{
  checkModeInput();

  if (ble.connected != lastBleState)
  {
    if (ble.connected)
      feedback.onBleConnected();
    else
      feedback.onBleDisconnected();
    lastBleState = ble.connected;
  }

  int8_t x1 = stick1.readX(), y1 = stick1.readY();
  int8_t x2 = stick2.readX(), y2 = stick2.readY();
  uint8_t btns = readActionButtons();

  if (currentMode == 'G')
  {
    ble.sendGamepad({btns, x1, y1, x2, y2});
  }
  else
  {
    ble.sendMouse({static_cast<uint8_t>(btns & 0x03),
                   static_cast<int8_t>(x1 / 8),
                   static_cast<int8_t>(y1 / 8),
                   static_cast<int8_t>(-y2 / 32)});
  }

  screen.render(currentMode, ble.connected, x1, y1, x2, y2);
  delay(Config::LOOP_DELAY_MS);
}