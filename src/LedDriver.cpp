#include "LedDriver.h"
#include <Arduino.h>
#include <math.h>
#if NC_LED_ENABLED
#include <FastLED.h>

namespace {
CRGB pixels[led_config::LED_COUNT];
}
#endif

bool LedDriver::begin() {
#if !NC_LED_ENABLED
  return false;
#else
  if (!led_config::kOutputEnabled) return false;
  if (begun_) return true;
  if (led_config::kColorOrderGrb)
    FastLED.addLeds<WS2812B, led_config::LED_DATA_PIN, GRB>(pixels, led_config::LED_COUNT);
  else
    FastLED.addLeds<WS2812B, led_config::LED_DATA_PIN, RGB>(pixels, led_config::LED_COUNT);
  FastLED.setBrightness(led_config::kMaxBrightness);
  FastLED.clear(true);
  begun_ = true;
  return true;
#endif
}

void LedDriver::update(const LedEnergyEngine& engine, uint32_t nowMs) {
#if !NC_LED_ENABLED
  (void)engine; (void)nowMs;
  return;
#else
  if (!led_config::kOutputEnabled || !begun_) return;
  if (static_cast<uint32_t>(nowMs - lastUpdateMs_) < led_config::kUpdateIntervalMs) return;
  lastUpdateMs_ = nowMs;
  if (led_config::kDiagnosticMode) {
    const uint32_t phase = (nowMs / 1800U) % 12U;
    for (uint8_t i = 0; i < led_config::LED_COUNT; ++i) {
      const uint8_t wave = static_cast<uint8_t>((nowMs / 12U + i * 22U) & 0xFFU);
      uint8_t level = static_cast<uint8_t>(8U + (sin8(wave) >> 2));
      CRGB c(0, 0, 0);
      if (phase == 0) c = (i == ((nowMs / 260U) % led_config::LED_COUNT)) ? CRGB::Red : CRGB::Black;
      else if (phase <= 4) c = phase == 1 ? CRGB(level, 0, 0) : phase == 2 ? CRGB(0, level, 0) : phase == 3 ? CRGB(0, 0, level) : CRGB(level, level, level);
      else if (phase == 5 || phase == 6) {
        const float progress = (nowMs % 1800U) / 1800.0f;
        const float center = phase == 5 ? progress * 7.0f : (1.0f - progress) * 7.0f;
        const float distance = static_cast<float>(i) - center;
        const float packet = expf(-distance * distance * 1.15f);
        const uint8_t packetLevel = static_cast<uint8_t>(4.0f + packet * 56.0f);
        c = CRGB(packetLevel, 0, 0);
      }
      else if (phase == 7) c = (i == ((nowMs / 150U) % 8U) || i == (7U - ((nowMs / 150U) % 8U))) ? CRGB(0, level, level) : CRGB::Black;
      else if (phase == 8) c = (i % 3 == 0) ? CRGB(level, 0, level) : (i % 3 == 1 ? CRGB(0, level, level) : CRGB(level, level, 0));
      else if (phase == 9) c = CRGB(0, 0, level / 2);
      else if (phase == 10) c = i == 0 ? CRGB(level, 0, 0) : CRGB(0, 0, level / 4);
      else c = i == 7 ? CRGB(level, level, level) : CRGB(0, 0, level / 4);
      pixels[i] = c;
    }
  } else {
    for (uint8_t i = 0; i < led_config::LED_COUNT; ++i) {
      const auto c = engine.pixel(i);
      pixels[i] = CRGB(c.r, c.g, c.b);
    }
  }
  const uint32_t started = micros();
  FastLED.show();
  lastTransmissionMicros_ = micros() - started;
#endif
}
