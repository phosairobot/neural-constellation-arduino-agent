#pragma once

#include <LovyanGFX.hpp>

// The only owner of the physical panel object and its initialization.
class DisplayDriver {
public:
  bool begin();
  lgfx::LGFX_Device& display() { return device_; }
  bool geometryValid() const;

private:
  class Device final : public lgfx::LGFX_Device {
  public:
    Device();

  private:
    lgfx::Panel_ILI9341 panel_;
    lgfx::Bus_SPI bus_;
  };

  Device device_;
};
