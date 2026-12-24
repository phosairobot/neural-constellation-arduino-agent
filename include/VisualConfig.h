#pragma once

#include <stdint.h>

// Artistic parameters are independent of BoardDisplayConfig hardware values.
namespace visual_config {
constexpr uint8_t kAmbientConstellationNodeCount = 15;
constexpr uint8_t kAmbientFieldNodeCount = 12;
constexpr uint8_t kAmbientInitialNodeCount =
    kAmbientConstellationNodeCount + kAmbientFieldNodeCount;
constexpr uint8_t kAmbientInitialConnectionCount = 20;
constexpr uint8_t kOperationalLiveEntityCapacity = 4 + 12 + 16;
constexpr uint8_t kOperationalFadeReserve = 8;
constexpr uint8_t kAmbientNodeCapacity = kAmbientInitialNodeCount + 5;
constexpr uint8_t kOperationalNodeCapacity =
    kOperationalLiveEntityCapacity + kOperationalFadeReserve;
constexpr uint8_t kMaxNodes = kAmbientNodeCapacity + kOperationalNodeCapacity;
constexpr uint8_t kMaxConnections = 70;
constexpr uint8_t kMaxParticles = 20;
constexpr uint8_t kGraphNodes = kAmbientConstellationNodeCount;
constexpr uint8_t kAmbientStars = kAmbientFieldNodeCount;
constexpr uint8_t kDecorativeFieldStarCount = 36;
constexpr uint8_t kInitialConnections = kAmbientInitialConnectionCount;
constexpr uint8_t kAmbientConnectionCapacity = 24;
constexpr uint8_t kOperationalConnectionCapacity = kMaxConnections - kAmbientConnectionCapacity;
constexpr uint8_t kInitialParticles = 8; // Ambient loops reserve eight of the shared twenty slots.
constexpr uint8_t kMaximumSemanticEffects = 8;
constexpr uint16_t kBackground = 0x0000;
constexpr uint16_t kTargetFrameMs = 40;
constexpr float kMaxDeltaSeconds = 0.20f;
constexpr float kMovementSpeed = 1.25f;       // pixels/second scale
constexpr float kSceneFadeInSeconds = 2.1f;
constexpr float kParticleSpeed = 0.105f;      // normalized edge progress/second
constexpr uint32_t kRandomSeed = 0x4E435354UL;

// Ambient and operational visual layers use separate graph slot partitions.
constexpr float kAmbientBrightness = 0.42f;
constexpr float kAmbientSaturation = 1.0f;
constexpr float kAmbientStarRadius = 1.0f;
constexpr float kAmbientGlowIntensity = 0.95f;
constexpr uint8_t kAmbientGlowRadius = 9;
constexpr float kAmbientCoreBrightness = 1.0f;
constexpr float kAmbientMotionSpeed = 0.30f;
constexpr float kAmbientConnectionOpacity = 0.52f;
constexpr float kAmbientPulseIntensity = 0.07f;

constexpr float kOperationalBrightness = 1.0f;
constexpr float kOperationalSaturation = 1.24f;
constexpr uint8_t kSessionCoreRadius = 2;
constexpr uint8_t kAgentCoreRadius = 3;
constexpr uint8_t kToolCoreRadius = 2;
constexpr uint8_t kSessionGlowRadius = 8;
constexpr uint8_t kAgentGlowRadius = 11;
constexpr uint8_t kToolGlowRadius = 9;
constexpr uint8_t kMainAgentGlowRadius = 14;
constexpr float kOperationalSpawnMinimum = 25.0f;
constexpr float kOperationalSpawnStep = 10.0f;
constexpr float kOperationalHaloGap = 3.0f;
constexpr float kSessionGlowIntensity = 1.00f;
constexpr float kAgentGlowIntensity = 0.86f;
constexpr float kToolGlowIntensity = 0.88f;
constexpr float kOperationalConnectionBrightness = 0.72f;
constexpr float kOperationalConnectionLifetimeSeconds = 18.0f;
constexpr float kOperationalBirthDurationSeconds = 1.5f;
constexpr float kSessionFadeDurationSeconds = 20.0f;
constexpr float kAgentFadeDurationSeconds = 15.0f;
constexpr float kToolFadeDurationSeconds = 15.0f;
constexpr float kMinimumActivitySeconds = 3.0f;
constexpr float kCompletionPulseSeconds = 1.0f;
constexpr float kVisualMemorySeconds = 30.0f;
constexpr float kVisualMemoryBrightness = 0.60f;
constexpr float kEventPulseIntensity = 0.78f;
constexpr float kEventEffectDurationSeconds = 2.8f;
constexpr float kErrorEffectDurationSeconds = 1.35f;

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
constexpr Palette kAmbientPalette = {{{72, 96, 128}, {76, 110, 128},
                                      {103, 87, 128}, {93, 102, 132}}};

inline RGB paletteColor(uint8_t index) {
  return kActivePalette.colors[index % kPaletteSize];
}
inline RGB ambientColor(uint8_t index) {
  return paletteColor(index);
}
}
