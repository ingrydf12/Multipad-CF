#include "MultipadBLE.h"
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>

namespace
{
  class ServerCallbacks : public NimBLEServerCallbacks
  {
  public:
    explicit ServerCallbacks(bool &flag) : connectedFlag_(flag) {}

    void onConnect(NimBLEServer *) override
    {
      connectedFlag_ = true;
    }

    void onDisconnect(NimBLEServer *) override
    {
      connectedFlag_ = false;
      NimBLEDevice::startAdvertising();
    }

  private:
    bool &connectedFlag_;
  };
}

void MultipadBLE::begin(const char *deviceName, const char *manufacturer)
{
  NimBLEDevice::init(deviceName);
  NimBLEDevice::setSecurityAuth(true, false, true);

  auto *server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks(connected));

  hid_ = new NimBLEHIDDevice(server);
  gpReport_ = hid_->inputReport(1);
  mouseReport_ = hid_->inputReport(2);

  hid_->manufacturer()->setValue(manufacturer);
  hid_->pnp(0x02, 0xe502, 0xa111, 0x0210);
  hid_->hidInfo(0x00, 0x01);
  hid_->reportMap(const_cast<uint8_t *>(HID::MULTIPAD_DESC.data), HID::MULTIPAD_DESC.len);
  hid_->startServices();
  hid_->setBatteryLevel(100);

  auto *adv = NimBLEDevice::getAdvertising();
  adv->setAppearance(HID_GAMEPAD);
  adv->addServiceUUID(hid_->hidService()->getUUID());
  adv->start();
}

void MultipadBLE::sendGamepad(const GamepadReport &report)
{
  if (!connected || !(report != lastGp_))
    return;
  gpReport_->setValue(reinterpret_cast<const uint8_t *>(&report), sizeof(report));
  gpReport_->notify();
  lastGp_ = report;
}

void MultipadBLE::sendMouse(const MouseReport &report)
{
  if (!connected)
    return;
  if (report.dx == 0 && report.dy == 0 && report.wheel == 0 && !(report != lastMouse_))
    return;
  mouseReport_->setValue(reinterpret_cast<const uint8_t *>(&report), sizeof(report));
  mouseReport_->notify();
  lastMouse_ = report;
}

void MultipadBLE::releaseAll()
{
  GamepadReport emptyGp{};
  MouseReport emptyMouse{};
  lastGp_ = emptyGp;
  lastMouse_ = emptyMouse;

  if (!connected)
    return;
  gpReport_->setValue(reinterpret_cast<const uint8_t *>(&emptyGp), sizeof(emptyGp));
  gpReport_->notify();
  mouseReport_->setValue(reinterpret_cast<const uint8_t *>(&emptyMouse), sizeof(emptyMouse));
  mouseReport_->notify();
}