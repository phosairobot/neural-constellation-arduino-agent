#include "LedEnergyEngine.h"
#include <cassert>
#include <cstdint>

static NormalizedEvent event(EventKind kind, uint32_t id, ToolCategory category = ToolCategory::OTHER) {
  NormalizedEvent e{}; e.kind = kind; e.eventId = id; e.toolCategory = category; return e;
}

int main() {
  assert(!led_config::kOutputEnabled); // Default/native build has no hardware output.
  assert(led_config::kMaxBrightness <= 40);
  assert(led_config::kGlobalBrightness <= 1.0f);
  LedEnergyEngine led;
  led.reset();
  assert(led.activeEffects() == 0);
  led.update(1000, 0, 0);
  const auto idle = led.pixel(0);
  assert(idle.b > idle.r); // Soft blue-violet ambient layer.
  assert(led.pixel(led_config::LED_COUNT).r == 0); // Bounds guard.

  auto start = event(EventKind::AGENT_STARTED, 1);
  led.accept(start);
  assert(led.activeEffects() == 1);
  led.update(1100, 1, 0);
  const float active = led.intensity();
  assert(active > 0.0f && active <= 1.0f);
  led.accept(event(EventKind::TOOL_STARTED, 2, ToolCategory::READ));
  assert(led.activeEffects() == 2);
  const auto readPixel = led.pixel(0);
  assert(readPixel.b > readPixel.r); // Read maps to electric blue.
  led.accept(event(EventKind::TOOL_COMPLETED, 3));
  assert(led.activeEffects() == 3); // Completion layers over continuing activity.
  led.accept(event(EventKind::TOOL_FAILED, 4));
  assert(led.activeEffects() == 4); // Error gets its own priority effect.
  led.accept(event(EventKind::TOOL_STARTED, 5, ToolCategory::SEARCH));
  led.accept(event(EventKind::TOOL_STARTED, 6, ToolCategory::EDIT));
  led.accept(event(EventKind::TOOL_STARTED, 7, ToolCategory::SHELL));
  assert(led.activeEffects() <= led_config::kMaxEffects);

  for (uint32_t i = 0; i < 30; ++i) led.accept(event(EventKind::PROMPT_RECEIVED, 10 + i));
  assert(led.activeEffects() <= led_config::kMaxEffects);
  led.accept(event(EventKind::TOOL_FAILED, 99)); // Red priority can displace an ordinary effect.
  led.update(5000, 0, 0);
  const float peak = led.intensity();
  for (uint32_t t = 5000; t <= 9000; t += 33) led.update(t, 0, 0);
  assert(led.activeEffects() == 0);
  assert(led.intensity() < peak); // Smooth decay after activity ends.
  for (uint8_t i = 0; i < led_config::LED_COUNT; ++i) {
    const auto p = led.pixel(i);
    assert(p.r <= 255 && p.g <= 255 && p.b <= 255);
  }
  return 0;
}
