#include "RenderEngine.h"
#include "EventSourceConfig.h"
#include "VisualRenderData.h"
#include "OperationalLayout.h"

#include <Arduino.h>
#include <math.h>
#include <stdio.h>

#ifndef NC_DISPLAY_TEST_MODE
#define NC_DISPLAY_TEST_MODE 0
#endif
#ifndef NC_SERIAL_DEBUG
#define NC_SERIAL_DEBUG 0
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
  return visual_render::rgb565(color, brightness);
}

visual_config::RGB saturatedColor(visual_config::RGB color,
                                  float saturation = visual_config::kColorSaturation) {
  return visual_render::saturate(color, saturation);
}

visual_config::RGB tintedCore(visual_config::RGB color) {
  const float white = visual_config::kCoreWhiteness;
  return {static_cast<uint8_t>(color.r + (255.0f - color.r) * white + 0.5f),
          static_cast<uint8_t>(color.g + (255.0f - color.g) * white + 0.5f),
          static_cast<uint8_t>(color.b + (255.0f - color.b) * white + 0.5f)};
}
}

RenderEngine::RenderEngine(lgfx::LGFX_Device& display)
    : display_(display), sprite_(&display), eventEngine_(constellation_),
      serialProtocol_(eventEngine_) {
  eventEngine_.setAcceptedEventCallback([](void* context, const NormalizedEvent& event) {
    static_cast<LedEnergyEngine*>(context)->accept(event);
  }, &ledEnergy_);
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
  eventEngine_.reset();
  ledEnergy_.reset();
  ledDriver_.begin();
  serialProtocol_.reset();
  nextSyntheticEvent_ = 6.0f;
  syntheticSessionId_ = 0;
  syntheticStage_ = 0;
  initializeRadialLookup();
  stats_.activeNodes = constellation_.activeNodeCount();
  stats_.ambientNodes = constellation_.activeNodeCount(NodeLayer::AMBIENT);
  stats_.operationalNodes = constellation_.activeNodeCount(NodeLayer::OPERATIONAL);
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
  ledEnergy_.update(nowMs, eventEngine_.agentCount(), eventEngine_.toolCount());
  ledDriver_.update(ledEnergy_, nowMs);
#if !NC_DISPLAY_TEST_MODE
  constellation_.update(elapsed * 0.001f);
#endif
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
#if NC_EVENT_SOURCE_MODE == 0
  runSyntheticScenario();
#endif
  const float fade = animationTime_ / visual_config::kSceneFadeInSeconds < 1.0f
                       ? animationTime_ / visual_config::kSceneFadeInSeconds : 1.0f;
  drawConstellation(fade);
#if NC_SERIAL_DEBUG
  drawSerialDebugOverlay();
#endif
#endif
  const uint32_t renderUs = micros() - renderStart;
  updateStats(nowMs, renderUs);
}

void RenderEngine::runSyntheticScenario() {
#if NC_EVENT_SOURCE_MODE == 0
  if (animationTime_ < nextSyntheticEvent_) return;
  if (syntheticStage_ == 0) ++syntheticSessionId_;
  const uint32_t agent = syntheticSessionId_ * 10U + 1U;
  const uint32_t tool = agent * 10U + 1U;
  NormalizedEvent event{};
  event.eventId = syntheticSessionId_ * 16U + syntheticStage_ + 1U;
  event.sessionId = syntheticSessionId_;
  event.agentId = agent;
  event.toolId = tool;
  switch (syntheticStage_) {
    case 0: event.kind = EventKind::SESSION_STARTED; event.agentId = event.toolId = 0; break;
    case 1: event.kind = EventKind::AGENT_STARTED; event.toolId = 0; break;
    case 2: event.kind = EventKind::TOOL_STARTED; break;
    case 3: event.kind = EventKind::TOOL_COMPLETED; break;
    case 4: event.kind = EventKind::AGENT_COMPLETED; event.toolId = 0; break;
    default: event.kind = EventKind::SESSION_COMPLETED; event.agentId = event.toolId = 0; break;
  }
  eventEngine_.process(event);
  ++syntheticStage_;
  if (syntheticStage_ > 5) { syntheticStage_ = 0; nextSyntheticEvent_ += 8.0f; }
  else nextSyntheticEvent_ += syntheticStage_ == 2 ? 1.8f : 1.5f;
#endif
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

void RenderEngine::drawSerialDebugOverlay() {
  const SerialProtocolStats& p = serialProtocol_.stats();
  const EventEngineStats& e = eventEngine_.stats();
  const char* mode = NC_EVENT_SOURCE_MODE == 1 ? "SERIAL" : "DEMO";
  const uint32_t rejected = p.invalidEvents + p.unsupportedVersions + p.oversizedMessages;
  char lines[16][64];
  snprintf(lines[0], sizeof(lines[0]), "NC SERIAL DEBUG | %s", mode);
  snprintf(lines[1], sizeof(lines[1]), "RX bytes: %lu", static_cast<unsigned long>(p.receivedBytes));
  snprintf(lines[2], sizeof(lines[2]), "JSON lines: %lu", static_cast<unsigned long>(p.receivedLines));
  snprintf(lines[3], sizeof(lines[3]), "Valid: %lu  Rejected: %lu", static_cast<unsigned long>(p.validEvents), static_cast<unsigned long>(rejected));
  snprintf(lines[4], sizeof(lines[4]), "Duplicates: %lu", static_cast<unsigned long>(e.duplicates));
  snprintf(lines[5], sizeof(lines[5]), "Engine accepted: %lu", static_cast<unsigned long>(e.accepted));
  snprintf(lines[6], sizeof(lines[6]), "Live S/A/T: %u/%u/%u", eventEngine_.sessionCount(), eventEngine_.agentCount(), eventEngine_.toolCount());
  snprintf(lines[7], sizeof(lines[7]), "Last event: %.23s", serialProtocol_.lastEventType());
  snprintf(lines[8], sizeof(lines[8]), "Last reject: %.31s", serialProtocol_.lastRejectionReason());
  snprintf(lines[9], sizeof(lines[9]), "Clusters:%u Min sep:%.1f", operational_layout::clusterCount(constellation_.graph()), operational_layout::minimumSeparation(constellation_.graph()));
  snprintf(lines[10], sizeof(lines[10]), "Operational nodes: %u",
           static_cast<unsigned>(constellation_.activeNodeCount(NodeLayer::OPERATIONAL)));
  display_.setTextColor(lgfx::color565(150, 235, 255), kBlack);
  display_.setTextDatum(top_left);
  snprintf(lines[11], sizeof(lines[11]), "Links A/O: %u/%u Sprite:%u", constellation_.activeConnectionCount(NodeLayer::AMBIENT), constellation_.activeConnectionCount(NodeLayer::OPERATIONAL), stats_.spriteEnabled);
  unsigned ambientParticles = 0, operationalParticles = 0;
  for (uint8_t i=0; i<constellation_.particleCount(); ++i) {
    const auto& particle = constellation_.particles()[i];
    const auto* edge = constellation_.graph().findConnection(particle.connectionId);
    if (particle.active && edge) { if (edge->layer == NodeLayer::AMBIENT) ++ambientParticles; else ++operationalParticles; }
  }
  snprintf(lines[12], sizeof(lines[12]), "Particles A/O:%u/%u Cap:%lu LastOK:%u", ambientParticles, operationalParticles, (unsigned long)e.capacityDrops, (unsigned)e.lastAccepted);
  snprintf(lines[13], sizeof(lines[13]), "Types %lu %lu %lu %lu %lu", (unsigned long)e.acceptedByType[0], (unsigned long)e.acceptedByType[1], (unsigned long)e.acceptedByType[2], (unsigned long)e.acceptedByType[3], (unsigned long)e.acceptedByType[4]);
  snprintf(lines[14], sizeof(lines[14]), "Types %lu %lu %lu %lu", (unsigned long)e.acceptedByType[5], (unsigned long)e.acceptedByType[6], (unsigned long)e.acceptedByType[7], (unsigned long)e.acceptedByType[8]);
  const auto& g = constellation_.graph().stats();
  snprintf(lines[15], sizeof(lines[15]), "Memory:%u Created:%lu Reclaimed:%lu", constellation_.graph().completedNodeCount(), (unsigned long)g.nodesCreated, (unsigned long)g.reclaimed);
#if NC_SERIAL_DEBUG
  // Rotate a second accounting page; the normal artwork has no overlay.
  const uint8_t page = (millis() / 6000U) % 4U;
  if (page == 1) {
    const auto& v = constellation_.effectStats();
    snprintf(lines[0], sizeof(lines[0]), "NC ACCOUNTING (draws are not perception)");
    snprintf(lines[1], sizeof(lines[1]), "Schema OK:%lu Engine OK:%lu", (unsigned long)p.parserAccepted, (unsigned long)e.accepted);
    snprintf(lines[2], sizeof(lines[2]), "Identity missing:%lu cap:%lu", (unsigned long)p.identityMissing, (unsigned long)p.identityCapacity);
    snprintf(lines[3], sizeof(lines[3]), "Engine missing:%lu invalid:%lu", (unsigned long)e.missingReferences, (unsigned long)e.invalidEvents);
    snprintf(lines[4], sizeof(lines[4]), "Engine dup:%lu cap:%lu", (unsigned long)e.duplicates, (unsigned long)e.capacityDrops);
    snprintf(lines[5], sizeof(lines[5]), "Nodes:%lu Links:%lu Completed:%lu", (unsigned long)g.nodesCreated, (unsigned long)g.connectionsCreated, (unsigned long)g.completed);
    snprintf(lines[6], sizeof(lines[6]), "Reclaim:%lu Reject node/link:%lu/%lu", (unsigned long)g.reclaimed, (unsigned long)g.nodeCapacityRejected, (unsigned long)g.connectionCapacityRejected);
    snprintf(lines[7], sizeof(lines[7]), "Min-life cap:%lu Memory:%u", (unsigned long)g.minimumLifetimeProtected, constellation_.graph().completedNodeCount());
    snprintf(lines[8], sizeof(lines[8]), "Effects applied:%lu replaced:%lu", (unsigned long)v.applied, (unsigned long)v.replaced);
    snprintf(lines[9], sizeof(lines[9]), "Packets emitted:%lu full:%lu", (unsigned long)v.particlesEmitted, (unsigned long)v.particlesCapacityDropped);
    snprintf(lines[10], sizeof(lines[10]), "Node draws:%lu Effect draws:%lu", (unsigned long)stats_.operationalNodeDraws, (unsigned long)stats_.semanticEffectDraws);
    snprintf(lines[11], sizeof(lines[11]), "Live S/A/T:%u/%u/%u", eventEngine_.sessionCount(), eventEngine_.agentCount(), eventEngine_.toolCount());
    snprintf(lines[12], sizeof(lines[12]), "Last reject:%.31s", serialProtocol_.lastRejectionReason());
  }
  if (page >= 2) {
    for (auto& line : lines) line[0]='\0';
    snprintf(lines[0], sizeof(lines[0]), "NC rejection reasons %u/2", page-1);
    for(uint8_t i=0;i<10;++i) {
      const uint8_t reason=(page-2)*10+i;
      snprintf(lines[i+1], sizeof(lines[i+1]), "%s:%lu", SerialProtocol::rejectionReasonName(reason),
               (unsigned long)p.rejectedByReason[reason]);
    }
  }
#endif
  for (uint8_t i = 0; i < 16; ++i) display_.drawString(lines[i], 4, 2 + i * 14);
}

void RenderEngine::drawArtOn(lgfx::LovyanGFX& canvas, float fade) {
  canvas.fillScreen(visual_config::kBackground);
  drawDecorativeFieldStars(canvas, fade);
  drawConnections(canvas, NodeLayer::AMBIENT, fade);
  drawLayerNodes(canvas, NodeLayer::AMBIENT, fade);
  drawLayerNodes(canvas, NodeLayer::OPERATIONAL, fade);
  drawConnections(canvas, NodeLayer::OPERATIONAL, fade);
  drawOperationalParticles(canvas, fade);
  drawSemanticEffects(canvas, fade);
}

void RenderEngine::drawDecorativeFieldStars(lgfx::LovyanGFX& canvas, float fade) {
  for (uint8_t i = 0; i < kStarCount; ++i) {
    const Star& star = stars_[i];
    const float twinkle = 0.5f + 0.5f * sinf(animationTime_ * 0.31f + star.phase * 0.11f);
    const visual_config::RGB color = saturatedColor(visual_config::ambientColor(i),
                                                     visual_config::kAmbientSaturation);
    const float brightness = visual_config::kAmbientBrightness * (0.28f + 0.16f * twinkle) * fade;
    canvas.drawPixel(star.x, star.y, scaledColor(color, brightness));
  }
}

void RenderEngine::drawConnections(lgfx::LovyanGFX& canvas, NodeLayer layer, float fade) {
  const Connection* connections = constellation_.connections();
  const GraphEngine& graph = constellation_.graph();
  for (uint8_t i = 0; i < constellation_.connectionCount(); ++i) {
    const Connection& edge = connections[i];
    if (!edge.active || edge.layer != layer) continue;
    const StarNode* from = graph.findNode(edge.sourceNodeId);
    const StarNode* to = graph.findNode(edge.destinationNodeId);
    if (from == nullptr || to == nullptr || from->layer != layer || to->layer != layer) continue;
    const float saturation = layer == NodeLayer::AMBIENT ? visual_config::kAmbientSaturation
                                                         : visual_config::kOperationalSaturation;
    const auto color = saturatedColor(from->color, saturation);
    const float brightness = visual_render::connectionBrightness(edge, *from, *to, fade);
    canvas.drawLine(static_cast<int32_t>(from->position.x), static_cast<int32_t>(from->position.y),
                    static_cast<int32_t>(to->position.x), static_cast<int32_t>(to->position.y),
                    scaledColor(color, brightness));
  }
}

void RenderEngine::drawOperationalParticles(lgfx::LovyanGFX& canvas, float fade) {
  const TravelingParticle* particles = constellation_.particles();
  const GraphEngine& graph = constellation_.graph();
  for (uint8_t i = 0; i < constellation_.particleCount(); ++i) {
    const TravelingParticle& particle = particles[i];
    if (!particle.active) continue;
    const Connection* edge = visual_render::particleEdge(graph, particle);
    if (edge == nullptr) continue;
    const StarNode* from = graph.findNode(edge->sourceNodeId);
    const StarNode* to = graph.findNode(edge->destinationNodeId);
    if (from == nullptr || to == nullptr) continue;
    const int32_t x = static_cast<int32_t>(from->position.x + (to->position.x - from->position.x) * particle.progress);
    const int32_t y = static_cast<int32_t>(from->position.y + (to->position.y - from->position.y) * particle.progress);
    const float particleFade = fade * (edge->layer == NodeLayer::AMBIENT ? 0.55f : visual_config::kOperationalBrightness) * edge->opacity *
                               (from->opacity < to->opacity ? from->opacity : to->opacity);
    drawLuminousStar(canvas, x, y, particle.color, 1.0f,
                     1, 3, visual_config::kParticleGlow,
                     visual_config::kParticleCoreBrightness,
                     static_cast<uint8_t>(i * 37U), particleFade, false,
                     visual_config::kOperationalSaturation);
  }
}

void RenderEngine::drawLayerNodes(lgfx::LovyanGFX& canvas, NodeLayer layer, float fade) {
  const StarNode* nodes = constellation_.nodes();
  for (uint8_t i = 0; i < constellation_.nodeCount(); ++i) {
    const StarNode& node = nodes[i];
    if (!node.active || node.layer != layer) continue;
    const int32_t x = static_cast<int32_t>(node.position.x + 0.5f);
    const int32_t y = static_cast<int32_t>(node.position.y + 0.5f);
    if (layer == NodeLayer::AMBIENT) {
      drawLuminousStar(canvas, x, y, node.color, node.energy,
                       static_cast<uint8_t>(visual_config::kAmbientStarRadius),
                       visual_config::kAmbientGlowRadius,
                       visual_config::kAmbientGlowIntensity,
                       visual_config::kAmbientCoreBrightness,
                       node.paletteIndex * 53U + static_cast<uint8_t>(node.id) * 19U,
                       fade * node.opacity * visual_config::kAmbientBrightness, false,
                       visual_config::kAmbientSaturation);
      continue;
    }
#if NC_SERIAL_DEBUG
    if (node.opacity > 0 && fade > 0) ++stats_.operationalNodeDraws;
#endif
    const bool primary = node.role == NodeRole::PRIMARY;
    const bool tool = node.role == NodeRole::TOOL;
    const bool session = node.role == NodeRole::SESSION;
    const uint8_t coreRadius = session ? visual_config::kSessionCoreRadius
                            : primary ? visual_config::kAgentCoreRadius
                            : tool ? visual_config::kToolCoreRadius : visual_config::kAgentCoreRadius;
    const uint8_t glowRadius = session ? visual_config::kSessionGlowRadius
                            : primary ? visual_config::kMainAgentGlowRadius
                            : tool ? visual_config::kToolGlowRadius : visual_config::kAgentGlowRadius;
    const float glowIntensity = session ? visual_config::kSessionGlowIntensity
                                : primary ? visual_config::kAgentGlowIntensity
                                : tool ? visual_config::kToolGlowIntensity : visual_config::kAgentGlowIntensity;
    drawLuminousStar(canvas, x, y, node.color, node.energy, coreRadius, glowRadius,
                     glowIntensity, visual_config::kOperationalBrightness,
                     node.paletteIndex * 53U + static_cast<uint8_t>(node.id) * 19U,
                     fade * node.opacity * visual_config::kOperationalBrightness, primary,
                     visual_config::kOperationalSaturation);
  }
}

void RenderEngine::drawSemanticEffects(lgfx::LovyanGFX& canvas, float fade) {
  const SemanticEffect* effects = constellation_.semanticEffects();
  const GraphEngine& graph = constellation_.graph();
  for (uint8_t i = 0; i < visual_config::kMaximumSemanticEffects; ++i) {
    const SemanticEffect& effect = effects[i];
    if (!effect.active || effect.durationSeconds <= 0.0f) continue;
    const StarNode* node = graph.findNode(effect.nodeId);
    if (node == nullptr || node->layer != NodeLayer::OPERATIONAL) continue;
    float progress = effect.ageSeconds / effect.durationSeconds;
    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;
    const float envelope = (1.0f - progress) * effect.intensity * fade;
    const int32_t x = static_cast<int32_t>(node->position.x + 0.5f);
    const int32_t y = static_cast<int32_t>(node->position.y + 0.5f);
    uint8_t radius = static_cast<uint8_t>(2.0f + progress * (visual_config::kMaxGlowRadius - 2U));
    int32_t edgeDistance = x;
    if (kCanvasWidth - 1 - x < edgeDistance) edgeDistance = kCanvasWidth - 1 - x;
    if (y < edgeDistance) edgeDistance = y;
    if (kCanvasHeight - 1 - y < edgeDistance) edgeDistance = kCanvasHeight - 1 - y;
    if (radius > edgeDistance) radius = static_cast<uint8_t>(edgeDistance);
    if (radius == 0) continue;
#if NC_SERIAL_DEBUG
    if (envelope > 0) ++stats_.semanticEffectDraws;
#endif
    const auto color = effect.color;
    if (!(color.r == 255 && color.g == 255 && color.b == 255))
    drawLuminousStar(canvas, x, y, color, effect.intensity, 1, radius, 0.42f, 0.26f,
                     static_cast<uint8_t>(effect.nodeId * 31U), envelope, false,
                     visual_config::kOperationalSaturation);
    canvas.drawCircle(x, y, radius, scaledColor(color, envelope * 0.62f));
  }
}

void RenderEngine::initializeRadialLookup() {
  for (uint8_t step = 0; step <= visual_config::kRadialLookupSteps; ++step) {
    const float t = static_cast<float>(step) / visual_config::kRadialLookupSteps;
    const float intensity = expf(-visual_config::kRadialFalloff * t * t);
    radialLookup_[step] = static_cast<uint8_t>(intensity * 255.0f + 0.5f);
  }
}

void RenderEngine::drawLuminousStar(lgfx::LovyanGFX& canvas, int32_t x, int32_t y,
                                    visual_config::RGB color, float energy,
                                    uint8_t coreRadius, uint8_t glowRadius,
                                    float glowIntensity, float coreBrightness,
                                    uint8_t phase, float fade, bool primary,
                                    float saturation) {
  if (energy < 0.0f) energy = 0.0f;
  if (energy > 1.0f) energy = 1.0f;
  if (fade < 0.0f) fade = 0.0f;
  if (fade > 1.0f) fade = 1.0f;
  if (glowRadius > visual_config::kMaxGlowRadius) glowRadius = visual_config::kMaxGlowRadius;
  if (glowRadius < coreRadius) glowRadius = coreRadius;

  // Clip the radial extent explicitly so even the direct-draw path never
  // submits an off-screen circle to the panel driver.
  if (x < 0 || x >= kCanvasWidth || y < 0 || y >= kCanvasHeight) return;
  int32_t edgeDistance = x;
  if (kCanvasWidth - 1 - x < edgeDistance) edgeDistance = kCanvasWidth - 1 - x;
  if (y < edgeDistance) edgeDistance = y;
  if (kCanvasHeight - 1 - y < edgeDistance) edgeDistance = kCanvasHeight - 1 - y;
  if (glowRadius > edgeDistance) glowRadius = static_cast<uint8_t>(edgeDistance);
  if (coreRadius > glowRadius) coreRadius = glowRadius;

  // Every star has its own phase and a slightly different breathing rate.
  const float localPhase = static_cast<float>(phase) * 0.071f;
  const float breath = sinf(animationTime_ * (0.31f + (phase % 7U) * 0.017f) + localPhase);
  const float pulse = 1.0f + visual_config::kPulseAmplitude * breath;
  const float energyScale = 0.72f + 0.28f * energy;
  const float haloScale = glowIntensity * energyScale * pulse * fade;
  const float radiusScale = 0.78f + 0.22f * energy + 0.035f * breath;
  const visual_config::RGB haloColor = saturatedColor(color, saturation);
  const visual_config::RGB coreColor = tintedCore(color);
  uint8_t activeGlowRadius = static_cast<uint8_t>(glowRadius * radiusScale + 0.5f);
  if (activeGlowRadius < coreRadius) activeGlowRadius = coreRadius;
  if (activeGlowRadius > glowRadius) activeGlowRadius = glowRadius;

  // Nested one-pixel radial bands use a startup-built exponential lookup.
  // No per-pixel floating point, readback, or frame-time allocation is needed.
  for (int32_t radius = activeGlowRadius; radius > coreRadius; --radius) {
    const uint8_t lookupIndex = static_cast<uint8_t>(
        (radius * visual_config::kRadialLookupSteps + activeGlowRadius / 2) / activeGlowRadius);
    const float falloff = radialLookup_[lookupIndex] / 255.0f;
    const float radial = visual_config::kOuterHaloIntensity +
        (visual_config::kInnerHaloIntensity - visual_config::kOuterHaloIntensity) * falloff;
    canvas.fillCircle(x, y, radius, scaledColor(haloColor, haloScale * radial));
  }

  // A saturated inner shell and a small bright tinted core retain hue on RGB565.
  const float innerBrightness = haloScale * visual_config::kInnerHaloIntensity;
  uint8_t innerRadius = static_cast<uint8_t>(coreRadius + 1U);
  if (innerRadius > activeGlowRadius) innerRadius = activeGlowRadius;
  canvas.fillCircle(x, y, innerRadius, scaledColor(haloColor, innerBrightness));
  if (primary && visual_config::kEnableDiffraction && activeGlowRadius > coreRadius + 2) {
    const uint8_t rayLength = static_cast<uint8_t>(activeGlowRadius / 3U);
    const uint16_t rayColor = scaledColor(haloColor, visual_config::kDiffractionBrightness * haloScale);
    canvas.drawFastHLine(x - rayLength, y, rayLength * 2 + 1, rayColor);
    canvas.drawFastVLine(x, y - rayLength, rayLength * 2 + 1, rayColor);
  }
  const float coreScale = coreBrightness * (0.74f + 0.26f * energy) *
                          (1.0f + visual_config::kPulseAmplitude * 0.30f * breath) * fade;
  canvas.fillCircle(x, y, coreRadius, scaledColor(coreColor, coreScale));
}

void RenderEngine::updateStats(uint32_t nowMs, uint32_t renderUs) {
  ++fpsFrameCount_;
  ++renderedFrames_;
  renderTimeTotalUs_ += renderUs;
  if (renderUs > stats_.maximumRenderUs) stats_.maximumRenderUs = renderUs;
  stats_.averageRenderUs = static_cast<uint32_t>(renderTimeTotalUs_ / renderedFrames_);
  stats_.activeNodes = constellation_.activeNodeCount();
  stats_.ambientNodes = constellation_.activeNodeCount(NodeLayer::AMBIENT);
  stats_.operationalNodes = constellation_.activeNodeCount(NodeLayer::OPERATIONAL);
  stats_.activeConnections = constellation_.activeConnectionCount();
  stats_.activeParticles = constellation_.activeParticleCount();
  const uint32_t elapsed = nowMs - fpsWindowStartMs_;
  if (elapsed >= 1000) {
    stats_.currentFps = fpsFrameCount_ * 1000.0f / elapsed;
    fpsFrameCount_ = 0;
    fpsWindowStartMs_ = nowMs;
  }
}
