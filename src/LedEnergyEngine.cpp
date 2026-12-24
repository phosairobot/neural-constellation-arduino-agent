#include "LedEnergyEngine.h"
#include <math.h>

namespace {
float clamp01(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }
visual_config::RGB add(visual_config::RGB a, visual_config::RGB b) {
  const uint16_t r = a.r + b.r, g = a.g + b.g, bl = a.b + b.b;
  return {static_cast<uint8_t>(r > 255 ? 255 : r),
          static_cast<uint8_t>(g > 255 ? 255 : g),
          static_cast<uint8_t>(bl > 255 ? 255 : bl)};
}
visual_config::RGB scale(visual_config::RGB c, float f) {
  f = clamp01(f);
  return {static_cast<uint8_t>(c.r * f), static_cast<uint8_t>(c.g * f),
          static_cast<uint8_t>(c.b * f)};
}
}

void LedEnergyEngine::reset() {
  for (auto& e : effects_) e = Effect{};
  nowMs_ = 0; elapsedSeconds_ = 0.0f; intensity_ = activityEnergy_ = 0.0f;
}

void LedEnergyEngine::addEffect(visual_config::RGB color, uint16_t duration, uint8_t kind) {
  // Coalesce same-class bursts; otherwise replace the oldest slot. Storage stays fixed.
  Effect* slot = nullptr;
  for (auto& e : effects_)
    if (e.active && e.kind == kind && e.color.r == color.r &&
        e.color.g == color.g && e.color.b == color.b) { slot = &e; break; }
  if (!slot) for (auto& e : effects_) if (!e.active) { slot = &e; break; }
  if (!slot) {
    // Red priority may displace lower-priority art. Completions and activity
    // never evict a different class when all six records are occupied.
    if (kind != 3) return;
    slot = nullptr;
    for (auto& e : effects_) {
      if (e.kind == 3) continue;
      if (!slot || static_cast<int32_t>(e.startedMs - slot->startedMs) < 0) slot = &e;
    }
    if (!slot) slot = &effects_[0];
  }
  slot->color = color;
  slot->startedMs = nowMs_;
  slot->durationMs = duration;
  slot->kind = kind;
  slot->active = true;
}

void LedEnergyEngine::accept(const NormalizedEvent& e) {
  const uint16_t pulseMs = static_cast<uint16_t>(led_config::kPulseDurationSeconds * 1000.0f);
  const uint16_t errorMs = static_cast<uint16_t>(led_config::kErrorDurationSeconds * 1000.0f);
  const uint16_t completeMs = static_cast<uint16_t>(led_config::kCompletionDurationSeconds * 1000.0f);
  switch (e.kind) {
    case EventKind::SESSION_STARTED: addEffect(led_config::kSession, 1800, 1); activityEnergy_ += 0.12f; break;
    case EventKind::PROMPT_RECEIVED: addEffect(led_config::kAgent, pulseMs, 1); activityEnergy_ += 0.14f; break;
    case EventKind::AGENT_STARTED:
      addEffect(e.parentAgentId ? led_config::kSubagent : led_config::kAgent, pulseMs, 1);
      activityEnergy_ += 0.16f; break;
    case EventKind::TOOL_STARTED: {
      visual_config::RGB c = led_config::kAgent;
      switch (e.toolCategory) {
        case ToolCategory::READ: c = led_config::kRead; break;
        case ToolCategory::SEARCH: c = led_config::kSearch; break;
        case ToolCategory::WRITE: case ToolCategory::EDIT: c = led_config::kWrite; break;
        case ToolCategory::SHELL: c = led_config::kShell; break;
        default: break;
      }
      addEffect(c, pulseMs, 1); activityEnergy_ += 0.10f; break;
    }
    case EventKind::TOOL_COMPLETED: addEffect(led_config::kComplete, completeMs, 2); break;
    case EventKind::TOOL_FAILED: case EventKind::AGENT_FAILED:
      addEffect(led_config::kError, errorMs, 3); break;
    case EventKind::AGENT_COMPLETED: addEffect(led_config::kComplete, completeMs, 2); break;
    case EventKind::SESSION_COMPLETED: addEffect(led_config::kComplete, completeMs, 2); break;
  }
  if (activityEnergy_ > 1.0f) activityEnergy_ = 1.0f;
}

void LedEnergyEngine::update(uint32_t now, uint8_t agents, uint8_t tools) {
  float dt = nowMs_ ? (now - nowMs_) * 0.001f : 0.0f;
  if (dt > 0.2f) dt = 0.2f;
  nowMs_ = now;
  elapsedSeconds_ += dt;
  for (auto& e : effects_)
    if (e.active && static_cast<uint32_t>(now - e.startedMs) >= e.durationMs) e.active = false;
  const float target = clamp01(agents * led_config::kEnergyPerAgent + tools * led_config::kEnergyPerTool);
  const float approach = 1.0f - expf(-led_config::kSmoothResponse * dt);
  intensity_ += (target - intensity_) * approach;
  activityEnergy_ *= expf(-led_config::kEnergyDecayPerSecond * dt);
  if (activityEnergy_ > intensity_) intensity_ += (activityEnergy_ - intensity_) * approach;
}

visual_config::RGB LedEnergyEngine::pixel(uint8_t index) const {
  if (index >= led_config::LED_COUNT) return {0, 0, 0};
  const float breath = 0.55f + 0.45f * (0.5f + 0.5f * sinf(elapsedSeconds_ * 6.2831853f / led_config::kAmbientBreathPeriodSeconds));
  const float p = static_cast<float>(index);
  const float ambientPhase = elapsedSeconds_ * 6.2831853f / led_config::kAmbientWavePeriodSeconds;
  const float ambientWave = 0.72f + 0.28f * (0.5f + 0.5f * sinf(ambientPhase - p * 0.72f));
  visual_config::RGB result = scale(led_config::kAmbient, led_config::kAmbientBrightness * breath * ambientWave);
  for (const auto& e : effects_) {
    if (!e.active) continue;
    const float age = static_cast<uint32_t>(nowMs_ - e.startedMs) * 0.001f;
    const float progress = age / (e.durationMs * 0.001f);
    const float center = fmodf(age * led_config::kPulseSpeedPixelsPerSecond, led_config::LED_COUNT * 2.0f);
    const float waveCenter = center <= led_config::LED_COUNT ? center : led_config::LED_COUNT * 2.0f - center;
    const float distance = fabsf(p - waveCenter);
    const float falloff = expf(-distance * distance * 0.42f);
    const float fade = (1.0f - progress) * (e.kind == 3 ? 0.72f : e.kind == 2 ? 0.54f : 0.85f);
    result = add(result, scale(e.color, falloff * fade * (led_config::kOperationalBrightness + intensity_ * 0.45f)));
  }
  return scale(result, led_config::kGlobalBrightness);
}

uint8_t LedEnergyEngine::activeEffects() const {
  uint8_t n = 0; for (const auto& e : effects_) n += e.active; return n;
}
