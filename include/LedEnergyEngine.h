#pragma once

#include "EventEngine.h"
#include "LedConfig.h"
#include <stdint.h>

class LedEnergyEngine {
public:
  void reset();
  void accept(const NormalizedEvent& event);
  void update(uint32_t nowMs, uint8_t activeAgents, uint8_t activeTools);
  visual_config::RGB pixel(uint8_t index) const;
  float intensity() const { return intensity_; }
  uint8_t activeEffects() const;

private:
  struct Effect {
    visual_config::RGB color{};
    uint32_t startedMs = 0;
    uint16_t durationMs = 0;
    uint8_t kind = 0;
    bool active = false;
  };
  Effect effects_[led_config::kMaxEffects]{};
  uint32_t nowMs_ = 0;
  float elapsedSeconds_ = 0.0f;
  float intensity_ = 0.0f;
  float activityEnergy_ = 0.0f;
  void addEffect(visual_config::RGB color, uint16_t durationMs, uint8_t kind);
};
