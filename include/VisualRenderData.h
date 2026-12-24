#pragma once
#include "GraphEngine.h"
namespace visual_render {
inline uint16_t rgb565(visual_config::RGB c, float brightness) {
  if (brightness < 0) brightness = 0;
  if (brightness > 1) brightness = 1;
  brightness *= visual_config::kGlobalVisualBrightness;
  if (brightness > 1) brightness = 1;
  const uint8_t r = c.r * brightness, g = c.g * brightness, b = c.b * brightness;
  return ((r & 248U) << 8) | ((g & 252U) << 3) | (b >> 3);
}
inline float connectionBrightness(const Connection& edge, const StarNode& a,
                                  const StarNode& b, float fade) {
  const float opacity = a.opacity < b.opacity ? a.opacity : b.opacity;
  return edge.energy * edge.opacity * opacity * fade *
    (edge.layer == NodeLayer::AMBIENT ? visual_config::kAmbientConnectionOpacity
                                    : visual_config::kOperationalConnectionBrightness);
}
inline const Connection* particleEdge(const GraphEngine& graph, const TravelingParticle& p) {
  return p.active ? graph.findConnection(p.connectionId) : nullptr;
}
}
