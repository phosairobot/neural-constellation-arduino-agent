#pragma once

#include "LedEnergyEngine.h"
#include <stdint.h>

class LedDriver {
public:
  bool begin();
  void update(const LedEnergyEngine& engine, uint32_t nowMs);
  uint32_t lastTransmissionMicros() const { return lastTransmissionMicros_; }
private:
  uint32_t lastUpdateMs_ = 0;
  uint32_t lastTransmissionMicros_ = 0;
  bool begun_ = false;
};
