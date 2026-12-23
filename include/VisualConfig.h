#pragma once

#include <stdint.h>

// Artistic parameters are independent of BoardDisplayConfig hardware values.
namespace visual_config {
constexpr uint8_t kMaxNodes = 35;
constexpr uint8_t kMaxConnections = 70;
constexpr uint8_t kMaxParticles = 20;
constexpr uint8_t kGraphNodes = 15;
constexpr uint8_t kAmbientStars = 12;
constexpr uint8_t kInitialConnections = 20;
constexpr uint8_t kInitialParticles = 12;
constexpr uint16_t kBackground = 0x0000;
constexpr uint16_t kTargetFrameMs = 40;
constexpr float kMaxDeltaSeconds = 0.20f;
constexpr float kMovementSpeed = 1.25f;       // pixels/second scale
constexpr float kPulseIntensity = 0.52f;
constexpr float kParticleSpeed = 0.105f;      // normalized edge progress/second
constexpr float kConnectionBrightness = 0.48f;
constexpr float kFadeInSeconds = 2.1f;
constexpr uint32_t kRandomSeed = 0x4E435354UL;

struct RGB { uint8_t r, g, b; };
constexpr RGB kPalette[] = {
  {74, 139, 255},  // blue
  {54, 220, 244},  // cyan
  {144, 105, 255}, // violet
  {204, 229, 255}, // cool white
};
constexpr uint8_t kPaletteSize = sizeof(kPalette) / sizeof(kPalette[0]);
}
