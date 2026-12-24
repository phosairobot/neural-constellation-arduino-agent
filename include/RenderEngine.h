#pragma once

#include <LovyanGFX.hpp>
#include "ConstellationEngine.h"
#include "EventEngine.h"
#include "LedDriver.h"
#include "SerialProtocol.h"
#include "EventSourceConfig.h"
#include <stdint.h>

struct RenderStats {
  float currentFps = 0.0f;
  uint32_t averageRenderUs = 0;
  uint32_t maximumRenderUs = 0;
  uint8_t activeNodes = 0;
  uint8_t ambientNodes = 0;
  uint8_t operationalNodes = 0;
  uint8_t activeConnections = 0;
  uint8_t activeParticles = 0;
  bool spriteEnabled = false;
#if NC_SERIAL_DEBUG
  uint32_t operationalNodeDraws = 0, semanticEffectDraws = 0;
#endif
};

class RenderEngine {
public:
  explicit RenderEngine(lgfx::LGFX_Device& display);
  void begin(uint32_t nowMs, uint32_t seed = visual_config::kRandomSeed);
  void update(uint32_t nowMs);
  void feedSerialByte(uint8_t byte) { serialProtocol_.feedByte(byte); }
  const SerialProtocolStats& protocolStats() const { return serialProtocol_.stats(); }
  const RenderStats& stats() const { return stats_; }

private:
  struct Star { int16_t x, y; uint8_t radius, phase; };
  struct Node { int16_t x, y; uint8_t phase; };
  void drawColorTest(uint32_t elapsedMs);
  void drawDiagnosticScene(float dt, uint32_t elapsedMs);
  void drawConstellation(float fade);
  void drawSerialDebugOverlay();
  void drawArtOn(lgfx::LovyanGFX& canvas, float fade);
  void drawDecorativeFieldStars(lgfx::LovyanGFX& canvas, float fade);
  void drawConnections(lgfx::LovyanGFX& canvas, NodeLayer layer, float fade);
  void drawLayerNodes(lgfx::LovyanGFX& canvas, NodeLayer layer, float fade);
  void drawOperationalParticles(lgfx::LovyanGFX& canvas, float fade);
  void drawSemanticEffects(lgfx::LovyanGFX& canvas, float fade);
  void drawLuminousStar(lgfx::LovyanGFX& canvas, int32_t x, int32_t y,
                        visual_config::RGB color, float energy,
                        uint8_t coreRadius, uint8_t glowRadius,
                        float glowIntensity, float coreBrightness,
                        uint8_t phase, float fade, bool primary,
                        float saturation = visual_config::kColorSaturation);
  void initializeRadialLookup();
  void updateStats(uint32_t nowMs, uint32_t renderUs);
  void runSyntheticScenario();

  lgfx::LGFX_Device& display_;
  lgfx::LGFX_Sprite sprite_;
  ConstellationEngine constellation_;
  EventEngine eventEngine_;
  LedEnergyEngine ledEnergy_;
  LedDriver ledDriver_;
  SerialProtocol serialProtocol_;
  RenderStats stats_;
  uint32_t previousMs_ = 0;
  uint32_t startMs_ = 0;
  uint32_t fpsWindowStartMs_ = 0;
  uint32_t fpsFrameCount_ = 0;
  uint32_t frameRemainder_ = 0;
  uint64_t renderTimeTotalUs_ = 0;
  uint32_t renderedFrames_ = 0;
  float animationTime_ = 0.0f;
  float nextSyntheticEvent_ = 6.0f;
  uint32_t syntheticSessionId_ = 0;
  uint8_t syntheticStage_ = 0;
  uint8_t radialLookup_[visual_config::kRadialLookupSteps + 1]{};
  static constexpr uint8_t kStarCount = visual_config::kDecorativeFieldStarCount;
  static constexpr uint8_t kNodeCount = 5;
  Star stars_[kStarCount];
  Node nodes_[kNodeCount];
};
