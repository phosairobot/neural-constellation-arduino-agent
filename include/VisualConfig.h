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
constexpr float kConnectionBrightness = 0.34f;
constexpr float kFadeInSeconds = 2.1f;
constexpr uint32_t kRandomSeed = 0x4E435354UL;

// Render profile tuned for the 320 x 240 RGB565 ILI9341 panel.
constexpr uint8_t kPrimaryCoreRadius = 3;
constexpr uint8_t kSecondaryCoreRadius = 2;
constexpr uint8_t kBackgroundCoreRadius = 1;
constexpr uint8_t kPrimaryGlowRadius = 12;
constexpr uint8_t kSecondaryGlowRadius = 8;
constexpr uint8_t kBackgroundGlowRadius = 3;
constexpr float kPrimaryGlowIntensity = 0.88f;
constexpr float kSecondaryGlowIntensity = 0.66f;
constexpr float kBackgroundGlowIntensity = 0.26f;
constexpr float kPrimaryCoreBrightness = 1.00f;
constexpr float kSecondaryCoreBrightness = 0.92f;
constexpr float kBackgroundCoreBrightness = 0.50f;
constexpr float kRadialFalloff = 2.20f;
constexpr float kPulseAmplitude = 0.09f;
constexpr float kParticleGlow = 0.78f;
constexpr float kParticleCoreBrightness = 0.84f;
constexpr float kColorSaturation = 1.12f;
constexpr float kCoreWhiteness = 0.18f;
constexpr float kInnerHaloIntensity = 0.96f;
constexpr float kOuterHaloIntensity = 0.32f;
constexpr float kGlobalVisualBrightness = 1.00f;
constexpr uint8_t kWarmAccentFrequency = 9; // one warm star per nine scene nodes
constexpr bool kEnableDiffraction = false;
constexpr float kDiffractionBrightness = 0.15f;
constexpr uint8_t kMaxGlowRadius = 14;
constexpr uint8_t kRadialLookupSteps = 16;

struct RGB { uint8_t r, g, b; };
enum class PalettePreset : uint8_t { COSMIC, NEURAL_ENERGY, DEEP_SPACE };
struct Palette { RGB colors[4]; };
constexpr Palette kCosmicPalette = {{{0x38, 0x7B, 0xFF}, {0x00, 0xCF, 0xFF},
                                     {0x90, 0x3D, 0xFF}, {0xE2, 0xF0, 0xFF}}};
constexpr Palette kNeuralEnergyPalette = {{{0x00, 0x7B, 0xFF}, {0x00, 0xE5, 0xFF},
                                           {0xB5, 0x2B, 0xFF}, {0xFF, 0xAD, 0x32}}};
constexpr Palette kDeepSpacePalette = {{{0x00, 0xC9, 0xFF}, {0xFF, 0x58, 0x30},
                                        {0xA8, 0x55, 0xF7}, {0xFF, 0xD1, 0x66}}};
constexpr PalettePreset kActivePalettePreset = PalettePreset::NEURAL_ENERGY;
constexpr Palette kActivePalette = kActivePalettePreset == PalettePreset::COSMIC
    ? kCosmicPalette
    : kActivePalettePreset == PalettePreset::DEEP_SPACE
        ? kDeepSpacePalette : kNeuralEnergyPalette;
constexpr uint8_t kPaletteSize = 4;

inline RGB paletteColor(uint8_t index) {
  return kActivePalette.colors[index % kPaletteSize];
}
}
