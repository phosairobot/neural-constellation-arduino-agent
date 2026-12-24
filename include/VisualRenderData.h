#pragma once
#include "GraphEngine.h"
namespace visual_render {
inline visual_config::RGB saturate(visual_config::RGB color, float saturation) {
  const float luminance = 0.2126f * color.r + 0.7152f * color.g + 0.0722f * color.b;
  float r = luminance + (color.r - luminance) * saturation;
  float g = luminance + (color.g - luminance) * saturation;
  float b = luminance + (color.b - luminance) * saturation;
  if (r < 0.0f) r = 0.0f; else if (r > 255.0f) r = 255.0f;
  if (g < 0.0f) g = 0.0f; else if (g > 255.0f) g = 255.0f;
  if (b < 0.0f) b = 0.0f; else if (b > 255.0f) b = 255.0f;
  return {static_cast<uint8_t>(r + 0.5f), static_cast<uint8_t>(g + 0.5f),
          static_cast<uint8_t>(b + 0.5f)};
}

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
