#pragma once
#include <HIDTypes.h>
#include <initializer_list>
#include <cstdint>
#include <cstddef>
#include "Config.h"

struct __attribute__((packed)) GamepadReport
{
  uint8_t buttons = 0;
  int8_t x = 0;
  int8_t y = 0;
  int8_t z = 0;
  int8_t rz = 0;

  bool operator!=(const GamepadReport &o) const
  {
    return buttons != o.buttons || x != o.x || y != o.y || z != o.z || rz != o.rz;
  }
};

struct __attribute__((packed)) MouseReport
{
  uint8_t buttons = 0;
  int8_t dx = 0;
  int8_t dy = 0;
  int8_t wheel = 0;

  bool operator!=(const MouseReport &o) const
  {
    return buttons != o.buttons || dx != o.dx || dy != o.dy || wheel != o.wheel;
  }
};

namespace HID
{
  enum Page : uint8_t
  {
    GenericDesktop = 0x01,
    Button = 0x09
  };
  enum Usage : uint8_t
  {
    Pointer = 0x01,
    Mouse = 0x02,
    GamePad = 0x05,
    X = 0x30,
    Y = 0x31,
    Z = 0x32,
    Rz = 0x35,
    Wheel = 0x38
  };
  enum Flags : uint8_t
  {
    DataVarAbs = 0x02,
    ConstPadding = 0x03,
    DataVarRel = 0x06
  };

  template <size_t MaxBytes>
  struct Builder
  {
    uint8_t data[MaxBytes]{};
    size_t len = 0;
    bool overflow = false;

    constexpr void push(std::initializer_list<uint8_t> bytes)
    {
      for (uint8_t b : bytes)
      {
        if (len < MaxBytes)
          data[len++] = b;
        else
          overflow = true;
      }
    }

    constexpr void buttons(uint8_t count)
    {
      const uint8_t pad = (8 - (count % 8)) % 8;
      push({USAGE_PAGE(1), Page::Button,
            USAGE_MINIMUM(1), 0x01,
            USAGE_MAXIMUM(1), count,
            LOGICAL_MINIMUM(1), 0x00,
            LOGICAL_MAXIMUM(1), 0x01,
            REPORT_SIZE(1), 0x01,
            REPORT_COUNT(1), count,
            HIDINPUT(1), Flags::DataVarAbs});
      if (pad > 0)
      {
        push({REPORT_SIZE(1), pad, REPORT_COUNT(1), 0x01, HIDINPUT(1), Flags::ConstPadding});
      }
    }

    constexpr void axis8(uint8_t axis, uint8_t flags)
    {
      push({USAGE_PAGE(1), Page::GenericDesktop,
            USAGE(1), axis,
            LOGICAL_MINIMUM(1), 0x81,
            LOGICAL_MAXIMUM(1), 0x7F,
            REPORT_SIZE(1), 0x08,
            REPORT_COUNT(1), 0x01,
            HIDINPUT(1), flags});
    }

    constexpr void axes8(uint8_t axis1, uint8_t axis2, uint8_t flags)
    {
      push({USAGE_PAGE(1), Page::GenericDesktop,
            USAGE(1), axis1,
            USAGE(1), axis2,
            LOGICAL_MINIMUM(1), 0x81,
            LOGICAL_MAXIMUM(1), 0x7F,
            REPORT_SIZE(1), 0x08,
            REPORT_COUNT(1), 0x02,
            HIDINPUT(1), flags});
    }
  };

  constexpr auto buildMultipadDescriptor()
  {
    Builder<256> b;

    b.push({USAGE_PAGE(1), Page::GenericDesktop,
            USAGE(1), Usage::GamePad,
            COLLECTION(1), 0x01,
            REPORT_ID(1), 0x01});
    b.buttons(Config::ACTION_COUNT);
    b.axes8(Usage::X, Usage::Y, Flags::DataVarAbs);
    b.axes8(Usage::Z, Usage::Rz, Flags::DataVarAbs);
    b.push({END_COLLECTION(0)});

    b.push({USAGE_PAGE(1), Page::GenericDesktop,
            USAGE(1), Usage::Mouse,
            COLLECTION(1), 0x01,
            REPORT_ID(1), 0x02,
            USAGE(1), Usage::Pointer,
            COLLECTION(1), 0x00});
    b.buttons(2);
    b.axes8(Usage::X, Usage::Y, Flags::DataVarRel);
    b.axis8(Usage::Wheel, Flags::DataVarRel);
    b.push({END_COLLECTION(0), END_COLLECTION(0)});

    return b;
  }

  constexpr auto MULTIPAD_DESC = buildMultipadDescriptor();
  static_assert(!MULTIPAD_DESC.overflow, "Buffer do descritor HID excedeu MaxBytes!");
}