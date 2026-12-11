#pragma once
#include <cstdint>
#include "HIDDescriptor.h"

class NimBLEHIDDevice;
class NimBLECharacteristic;

class MultipadBLE
{
public:
  bool connected = false;

  void begin(const char *deviceName, const char *manufacturer);
  void sendGamepad(const GamepadReport &report);
  void sendMouse(const MouseReport &report);
  void releaseAll();

private:
  NimBLEHIDDevice *hid_ = nullptr;
  NimBLECharacteristic *gpReport_ = nullptr;
  NimBLECharacteristic *mouseReport_ = nullptr;
  GamepadReport lastGp_{};
  MouseReport lastMouse_{};
};