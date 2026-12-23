#include "RenderEngine.h"

#include <Arduino.h>
#include <math.h>

#ifndef NC_DISPLAY_TEST_MODE
#define NC_DISPLAY_TEST_MODE 0
#endif

namespace {
constexpr uint32_t kColorTestDurationMs = 4500;
constexpr uint16_t kBlack = visual_config::kBackground;
constexpr uint16_t kWhite = 0xFFFF;
constexpr uint16_t kRed = 0xF800;
constexpr uint16_t kGreen = 0x07E0;
constexpr uint16_t kBlue = 0x001F;
constexpr int32_t kCanvasWidth = 320;
constexpr int32_t kCanvasHeight = 240;
constexpr uint32_t kFullFrameBytes = kCanvasWidth * kCanvasHeight * 2;
constexpr uint32_t kHeapReserveAfterSprite = 48 * 1024;

uint16_t scaledColor(visual_config::RGB color, float brightness) {
  if (brightness < 0.0f) brightness = 0.0f;
  if (brightness > 1.0f) brightness = 1.0f;
  return lgfx::color565(static_cast<uint8_t>(color.r * brightness),
                        static_cast<uint8_t>(color.g * brightness),
                        static_cast<uint8_t>(color.b * brightness));
}
}

RenderEngine::RenderEngine(lgfx::LGFX_Device& display)
    : display_(display), sprite_(&display) {
  // Fixed, deterministic positions keep the preserved hardware diagnostic bounded.
  for (uint8_t i = 0; i < kStarCount; ++i) {
    stars_[i] = {static_cast<int16_t>((i * 73 + 19) % 320),
                 static_cast<int16_t>((i * 47 + 11) % 240),
                 static_cast<uint8_t>(1 + (i % 2)), static_cast<uint8_t>(i * 17)};
  }
  const int16_t x[kNodeCount] = {38, 101, 161, 224, 279};
  const int16_t y[kNodeCount] = {77, 165, 83, 163, 91};
  for (uint8_t i = 0; i < kNodeCount; ++i) nodes_[i] = {x[i], y[i], static_cast<uint8_t>(i * 41)};
}

void RenderEngine::begin(uint32_t nowMs, uint32_t seed) {
  startMs_ = previousMs_ = fpsWindowStartMs_ = nowMs;
  fpsFrameCount_ = frameRemainder_ = 0;
  renderTimeTotalUs_ = 0;
  renderedFrames_ = 0;
  animationTime_ = 0.0f;
  stats_ = RenderStats{};
  constellation_.begin(seed);
  stats_.activeNodes = constellation_.activeNodeCount();
  stats_.activeConnections = constellation_.activeConnectionCount();
  stats_.activeParticles = constellation_.activeParticleCount();
  display_.fillScreen(kBlack);
#if !NC_DISPLAY_TEST_MODE
  // Internal RAM only. Failure leaves a checked, direct-draw path available.
  sprite_.setPsram(false);
  sprite_.setColorDepth(16);
  if (ESP.getFreeHeap() >= kFullFrameBytes + kHeapReserveAfterSprite) {
    stats_.spriteEnabled = sprite_.createSprite(kCanvasWidth, kCanvasHeight) != nullptr;
  }
#endif
}

void RenderEngine::update(uint32_t nowMs) {
  const uint32_t elapsed = nowMs - previousMs_;
  previousMs_ = nowMs;
  frameRemainder_ += elapsed;
  if (frameRemainder_ < visual_config::kTargetFrameMs) return;
  const uint32_t frameMs = frameRemainder_;
  frameRemainder_ %= visual_config::kTargetFrameMs;
  float dt = frameMs * 0.001f;
  if (dt > visual_config::kMaxDeltaSeconds) dt = visual_config::kMaxDeltaSeconds;
  animationTime_ += dt;

  const uint32_t sinceStart = nowMs - startMs_;
  const uint32_t renderStart = micros();
#if NC_DISPLAY_TEST_MODE
  if (sinceStart < kColorTestDurationMs) drawColorTest(sinceStart);
  else drawDiagnosticScene(dt, sinceStart - kColorTestDurationMs);
#else
  (void)sinceStart;
  constellation_.update(dt);
  const float fade = animationTime_ / visual_config::kFadeInSeconds < 1.0f
                       ? animationTime_ / visual_config::kFadeInSeconds : 1.0f;
  drawConstellation(fade);
#endif
  const uint32_t renderUs = micros() - renderStart;
  updateStats(nowMs, renderUs);
}

void RenderEngine::drawColorTest(uint32_t elapsedMs) {
  const uint8_t phase = static_cast<uint8_t>(elapsedMs / 1500);
  const uint16_t colors[3] = {kRed, kGreen, kBlue};
  const uint16_t color = colors[phase < 3 ? phase : 2];
  display_.fillScreen(color);
  display_.drawRect(1, 1, 318, 238, kWhite);
  display_.drawRect(4, 4, 312, 232, kBlack);
  display_.setTextColor(kWhite, color);
  display_.setTextDatum(middle_center);
  display_.drawString("NEURAL CONSTELLATION", 160, 112);
  display_.drawString(phase == 0 ? "RED" : phase == 1 ? "GREEN" : "BLUE", 160, 132);
  display_.setTextDatum(top_left);
}

void RenderEngine::drawDiagnosticScene(float, uint32_t elapsedMs) {
  display_.fillScreen(kBlack);
  display_.drawRect(0, 0, 320, 240, lgfx::color565(28, 62, 92));
  display_.drawFastHLine(8, 8, 12, kRed);
  display_.drawFastHLine(300, 8, 12, kGreen);
  display_.drawFastHLine(8, 232, 12, kBlue);
  display_.drawFastHLine(300, 232, 12, kWhite);

  for (uint8_t i = 0; i < kStarCount; ++i) {
    const Star& star = stars_[i];
    const float twinkle = 0.5f + 0.5f * sinf(animationTime_ * 1.7f + star.phase * 0.11f);
    const uint8_t level = static_cast<uint8_t>(45 + twinkle * 160);
    display_.drawPixel(star.x, star.y, lgfx::color565(level / 2, level / 2, level));
    if (star.radius > 1 && twinkle > 0.78f) display_.drawPixel(star.x + 1, star.y, lgfx::color565(90, 100, 145));
  }

  const float drift = elapsedMs * 0.001f;
  for (uint8_t i = 0; i < kNodeCount; ++i) {
    const Node& a = nodes_[i];
    const Node& b = nodes_[(i + 1) % kNodeCount];
    const float pulse = 0.5f + 0.5f * sinf(animationTime_ * 1.25f + a.phase * 0.06f);
    const uint8_t glow = static_cast<uint8_t>(48 + pulse * 105);
    display_.drawLine(a.x, a.y, b.x, b.y, lgfx::color565(12, glow / 2, glow));
    const int16_t px = static_cast<int16_t>(a.x + (b.x - a.x) * (0.5f + 0.5f * sinf(drift + a.phase)));
    const int16_t py = static_cast<int16_t>(a.y + (b.y - a.y) * (0.5f + 0.5f * cosf(drift * 0.8f + a.phase)));
    display_.fillCircle(px, py, 2, lgfx::color565(80, 175, 255));
    display_.fillCircle(a.x, a.y, static_cast<int32_t>(2 + pulse * 3), lgfx::color565(20, glow / 2, glow));
    display_.fillCircle(a.x, a.y, 2, lgfx::color565(180, 225, 255));
  }
}

void RenderEngine::drawConstellation(float fade) {
  if (stats_.spriteEnabled) {
    drawArtOn(sprite_, fade);
    sprite_.pushSprite(&display_, 0, 0);
  } else {
    drawArtOn(display_, fade);
  }
}

void RenderEngine::drawArtOn(lgfx::LovyanGFX& canvas, float fade) {
  canvas.fillScreen(visual_config::kBackground);
  const StarNode* nodes = constellation_.nodes();
  const Connection* connections = constellation_.connections();
  const TravelingParticle* particles = constellation_.particles();

  // Connections stay fine and dim so the stars remain the visual focus.
  for (uint8_t i = 0; i < constellation_.connectionCount(); ++i) {
    const Connection& edge = connections[i];
    if (!edge.active || edge.sourceNode >= constellation_.nodeCount() ||
        edge.destinationNode >= constellation_.nodeCount()) continue;
    const StarNode& from = nodes[edge.sourceNode];
    const StarNode& to = nodes[edge.destinationNode];
    if (!from.active || !to.active) continue;
    const auto color = visual_config::kPalette[i % visual_config::kPaletteSize];
    const float brightness = edge.energy * visual_config::kConnectionBrightness * fade;
    canvas.drawLine(static_cast<int32_t>(from.position.x), static_cast<int32_t>(from.position.y),
                    static_cast<int32_t>(to.position.x), static_cast<int32_t>(to.position.y),
                    scaledColor(color, brightness));
  }

  // Small traveling lights sit above the line layer and below the star cores.
  for (uint8_t i = 0; i < constellation_.particleCount(); ++i) {
    const TravelingParticle& particle = particles[i];
    if (!particle.active || particle.connectionIndex >= constellation_.connectionCount()) continue;
    const Connection& edge = connections[particle.connectionIndex];
    if (!edge.active || edge.sourceNode >= constellation_.nodeCount() ||
        edge.destinationNode >= constellation_.nodeCount()) continue;
    const StarNode& from = nodes[edge.sourceNode];
    const StarNode& to = nodes[edge.destinationNode];
    const int32_t x = static_cast<int32_t>(from.position.x + (to.position.x - from.position.x) * particle.progress);
    const int32_t y = static_cast<int32_t>(from.position.y + (to.position.y - from.position.y) * particle.progress);
    canvas.drawPixel(x, y, scaledColor(particle.color, 0.92f * fade));
  }

  // A tiny two-pixel halo and a sharp core avoid large filled shapes.
  for (uint8_t i = 0; i < constellation_.nodeCount(); ++i) {
    const StarNode& node = nodes[i];
    if (!node.active) continue;
    const int32_t x = static_cast<int32_t>(node.position.x + 0.5f);
    const int32_t y = static_cast<int32_t>(node.position.y + 0.5f);
    const float glow = (0.10f + node.energy * 0.22f) * fade;
    const float breathing = 0.86f + 0.14f * sinf(animationTime_ * 0.72f + node.pulsePhase);
    canvas.fillCircle(x, y, 2, scaledColor(node.color, glow));
    const float core = (0.42f + node.energy * 0.48f) * breathing * fade;
    canvas.drawPixel(x, y, scaledColor(node.color, core));
    if (node.radius > 1.15f && node.energy > 0.53f) {
      canvas.drawPixel(x + 1, y, scaledColor(node.color, core * 0.55f));
    }
  }
}

void RenderEngine::updateStats(uint32_t nowMs, uint32_t renderUs) {
  ++fpsFrameCount_;
  ++renderedFrames_;
  renderTimeTotalUs_ += renderUs;
  if (renderUs > stats_.maximumRenderUs) stats_.maximumRenderUs = renderUs;
  stats_.averageRenderUs = static_cast<uint32_t>(renderTimeTotalUs_ / renderedFrames_);
  stats_.activeNodes = constellation_.activeNodeCount();
  stats_.activeConnections = constellation_.activeConnectionCount();
  stats_.activeParticles = constellation_.activeParticleCount();
  const uint32_t elapsed = nowMs - fpsWindowStartMs_;
  if (elapsed >= 1000) {
    stats_.currentFps = fpsFrameCount_ * 1000.0f / elapsed;
    fpsFrameCount_ = 0;
    fpsWindowStartMs_ = nowMs;
  }
}
