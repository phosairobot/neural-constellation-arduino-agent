#pragma once

#include "VisualConfig.h"
#include <stdint.h>

#ifndef NC_LED_ENABLED
#define NC_LED_ENABLED 0
#endif
#ifndef NC_LED_DIAGNOSTIC
#define NC_LED_DIAGNOSTIC 0
#endif

namespace led_config {
constexpr int LED_DATA_PIN = 10; // Nano ESP32 physical D7 maps to ESP32 GPIO10.
constexpr uint8_t LED_COUNT = 8;
constexpr bool kWs2812Compatible = true; // Provisional until the strip is identified.
constexpr bool kColorOrderGrb = true;    // Configurable; pending physical validation.
constexpr uint8_t kMaxBrightness = 40;   // Conservative software cap (40/255).
constexpr uint16_t kCurrentLimitMilliAmps = 250; // Software estimate, not a supply rating.
constexpr bool kOutputEnabled = NC_LED_ENABLED != 0;
constexpr bool kDiagnosticMode = NC_LED_DIAGNOSTIC != 0;
constexpr uint8_t kMaxEffects = 6;
constexpr uint16_t kUpdateIntervalMs = 33;
constexpr float kAmbientBrightness = 0.10f;
constexpr float kOperationalBrightness = 0.22f;
constexpr float kGlobalBrightness = 0.70f;
constexpr float kEnergyPerAgent = 0.16f;
constexpr float kEnergyPerTool = 0.08f;
constexpr float kEnergyDecayPerSecond = 0.45f;
constexpr float kPulseSpeedPixelsPerSecond = 4.0f;
constexpr float kPulseDurationSeconds = 2.2f;
constexpr float kErrorDurationSeconds = 1.35f;
constexpr float kCompletionDurationSeconds = 0.9f;
constexpr float kAmbientWavePeriodSeconds = 8.5f;
constexpr float kAmbientBreathPeriodSeconds = 6.5f;
constexpr float kSmoothResponse = 2.8f;

constexpr visual_config::RGB kRead{0, 123, 255};
constexpr visual_config::RGB kSearch{0, 229, 255};
constexpr visual_config::RGB kWrite{255, 173, 50};
constexpr visual_config::RGB kShell{255, 220, 40};
constexpr visual_config::RGB kAgent{181, 43, 255};
constexpr visual_config::RGB kSubagent{255, 40, 230};
constexpr visual_config::RGB kError{255, 38, 72};
constexpr visual_config::RGB kComplete{255, 255, 255};
constexpr visual_config::RGB kSession{0, 229, 255};
constexpr visual_config::RGB kAmbient{67, 75, 156};
}
