#pragma once

#include <LovyanGFX.hpp>
#include "ConstellationEngine.h"
#include <stdint.h>

struct RenderStats {
  float currentFps = 0.0f;
  uint32_t averageRenderUs = 0;
  uint32_t maximumRenderUs = 0;
  uint8_t activeNodes = 0;
  uint8_t activeConnections = 0;
  uint8_t activeParticles = 0;
  bool spriteEnabled = false;
};

class RenderEngine {
public:
  explicit RenderEngine(lgfx::LGFX_Device& display);
  void begin(uint32_t nowMs, uint32_t seed = visual_config::kRandomSeed);
  void update(uint32_t nowMs);
  const RenderStats& stats() const { return stats_; }

private:
  struct Star { int16_t x, y; uint8_t radius, phase; };
  struct Node { int16_t x, y; uint8_t phase; };
  void drawColorTest(uint32_t elapsedMs);
  void drawDiagnosticScene(float dt, uint32_t elapsedMs);
  void drawConstellation(float fade);
  void drawArtOn(lgfx::LovyanGFX& canvas, float fade);
  void drawLuminousStar(lgfx::LovyanGFX& canvas, int32_t x, int32_t y,
                        visual_config::RGB color, float energy,
                        uint8_t coreRadius, uint8_t glowRadius,
                        float glowIntensity, float coreBrightness,
                        uint8_t phase, float fade, bool primary);
  void initializeRadialLookup();
  void updateStats(uint32_t nowMs, uint32_t renderUs);

  lgfx::LGFX_Device& display_;
  lgfx::LGFX_Sprite sprite_;
  ConstellationEngine constellation_;
  RenderStats stats_;
  uint32_t previousMs_ = 0;
  uint32_t startMs_ = 0;
  uint32_t fpsWindowStartMs_ = 0;
  uint32_t fpsFrameCount_ = 0;
  uint32_t frameRemainder_ = 0;
  uint64_t renderTimeTotalUs_ = 0;
  uint32_t renderedFrames_ = 0;
  float animationTime_ = 0.0f;
  uint8_t radialLookup_[visual_config::kRadialLookupSteps + 1]{};
  static constexpr uint8_t kStarCount = 36;
  static constexpr uint8_t kNodeCount = 5;
  Star stars_[kStarCount];
  Node nodes_[kNodeCount];
};
