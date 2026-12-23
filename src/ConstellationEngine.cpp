#include "ConstellationEngine.h"

#include <math.h>

namespace {
static_assert(visual_config::kGraphNodes + visual_config::kAmbientStars <= visual_config::kMaxNodes,
              "Initial visual node count must fit its fixed array");
static_assert(visual_config::kInitialConnections <= visual_config::kMaxConnections,
              "Initial visual connection count must fit its fixed array");
constexpr float kPi = 3.14159265358979323846f;
constexpr float kBoundsLeft = 13.0f;
constexpr float kBoundsRight = 307.0f;
constexpr float kBoundsTop = 13.0f;
constexpr float kBoundsBottom = 227.0f;
const float kLocalX[5] = {-18.0f, 12.0f, 21.0f, -1.0f, -20.0f};
const float kLocalY[5] = {-8.0f, -17.0f, 4.0f, 19.0f, 6.0f};
const float kGroupX[3] = {66.0f, 160.0f, 254.0f};
const float kGroupY[3] = {82.0f, 158.0f, 82.0f};

uint8_t choosePaletteIndex(uint8_t preferred, uint8_t nodeIndex) {
  if (visual_config::kWarmAccentFrequency != 0 &&
      (nodeIndex + 1U) % visual_config::kWarmAccentFrequency == 0) {
    if (visual_config::kActivePalettePreset == visual_config::PalettePreset::DEEP_SPACE) {
      return ((nodeIndex / visual_config::kWarmAccentFrequency) & 1U) ? 3 : 1;
    }
    return 3;
  }
  return preferred;
}
}

void ConstellationEngine::begin(uint32_t seed) {
  randomState_ = seed ? seed : visual_config::kRandomSeed;
  nodeCount_ = connectionCount_ = particleCount_ = 0;
  sceneAge_ = 0.0f;
  pulseCountdown_ = 2.2f + randomUnit() * 2.3f;

  for (uint8_t group = 0; group < 3; ++group) {
    for (uint8_t local = 0; local < 5; ++local) {
      if (nodeCount_ >= visual_config::kMaxNodes) break;
      const uint8_t preferred = static_cast<uint8_t>((group + local / 2 + (random32() & 1U)) % 3U);
      const uint8_t palette = choosePaletteIndex(preferred, nodeCount_);
      const auto color = visual_config::paletteColor(palette);
      const float jitterX = (randomUnit() - 0.5f) * 7.0f;
      const float jitterY = (randomUnit() - 0.5f) * 7.0f;
      const float drift = visual_config::kMovementSpeed * (0.32f + randomUnit() * 0.42f);
      const float angle = randomUnit() * 2.0f * kPi;
      nodes_[nodeCount_++] = {
        {kGroupX[group] + kLocalX[local] + jitterX, kGroupY[group] + kLocalY[local] + jitterY},
        {cosf(angle) * drift, sinf(angle) * drift},
        0.8f + randomUnit() * 0.65f,
        color,
        0.34f + randomUnit() * 0.36f,
        randomUnit() * 2.0f * kPi,
        0.34f + randomUnit() * 0.24f,
        palette,
        true
      };
    }
  }

  // Unconnected field stars add depth without increasing graph density.
  for (uint8_t i = 0; i < visual_config::kAmbientStars && nodeCount_ < visual_config::kMaxNodes; ++i) {
    const uint8_t preferred = static_cast<uint8_t>((i + 2) % 3U);
    const uint8_t palette = choosePaletteIndex(preferred, nodeCount_);
    const auto color = visual_config::paletteColor(palette);
    const float angle = randomUnit() * 2.0f * kPi;
    const float speed = visual_config::kMovementSpeed * (0.08f + randomUnit() * 0.14f);
    const float energy = 0.16f + randomUnit() * 0.20f;
    nodes_[nodeCount_++] = {
      {20.0f + randomUnit() * 280.0f, 18.0f + randomUnit() * 204.0f},
      {cosf(angle) * speed, sinf(angle) * speed},
      0.7f + randomUnit() * 0.35f,
      color,
      energy,
      randomUnit() * 2.0f * kPi,
      energy,
      palette,
      true
    };
  }

  // Five-node constellations with a few inner chords and two quiet bridges.
  for (uint8_t group = 0; group < 3; ++group) {
    const uint8_t first = group * 5;
    for (uint8_t local = 0; local < 5; ++local) {
      addConnection(first + local, first + ((local + 1) % 5), 0.52f + randomUnit() * 0.18f,
                    randomUnit() * 2.0f * kPi);
    }
    addConnection(first, first + 2, 0.40f, randomUnit() * 2.0f * kPi);
  }
  addConnection(2, 7, 0.40f, randomUnit() * 2.0f * kPi);
  addConnection(7, 12, 0.36f, randomUnit() * 2.0f * kPi);

  particleCount_ = visual_config::kInitialParticles < visual_config::kMaxParticles
                     ? visual_config::kInitialParticles : visual_config::kMaxParticles;
  for (uint8_t i = 0; i < particleCount_; ++i) {
    const uint8_t edge = static_cast<uint8_t>((static_cast<uint16_t>(i) * connectionCount_) / particleCount_);
    const uint8_t palette = nodes_[connections_[edge].sourceNode].paletteIndex;
    const auto color = visual_config::paletteColor(palette);
    particles_[i] = {edge, randomUnit(), visual_config::kParticleSpeed * (0.7f + randomUnit() * 0.7f),
                     color, true};
  }
  rebuildCounts();
}

void ConstellationEngine::update(float dtSeconds) {
  if (dtSeconds <= 0.0f) return;
  if (dtSeconds > visual_config::kMaxDeltaSeconds) dtSeconds = visual_config::kMaxDeltaSeconds;
  sceneAge_ += dtSeconds;

  for (uint8_t i = 0; i < nodeCount_; ++i) {
    StarNode& node = nodes_[i];
    if (!node.active) continue;
    const float wobble = 0.22f * sinf(sceneAge_ * 0.29f + node.pulsePhase);
    node.position.x += (node.velocity.x + wobble) * dtSeconds;
    node.position.y += (node.velocity.y + 0.65f * wobble) * dtSeconds;
    if (node.position.x < kBoundsLeft) { node.position.x = kBoundsLeft; node.velocity.x = fabsf(node.velocity.x); }
    if (node.position.x > kBoundsRight) { node.position.x = kBoundsRight; node.velocity.x = -fabsf(node.velocity.x); }
    if (node.position.y < kBoundsTop) { node.position.y = kBoundsTop; node.velocity.y = fabsf(node.velocity.y); }
    if (node.position.y > kBoundsBottom) { node.position.y = kBoundsBottom; node.velocity.y = -fabsf(node.velocity.y); }
    const float floorEnergy = node.baseEnergy;
    node.energy -= 0.22f * dtSeconds;
    if (node.energy < floorEnergy) node.energy = floorEnergy;
  }

  pulseCountdown_ -= dtSeconds;
  if (pulseCountdown_ <= 0.0f && nodeCount_ != 0) {
    const uint8_t target = static_cast<uint8_t>(random32() % visual_config::kGraphNodes);
    if (target < nodeCount_ && nodes_[target].active) {
      nodes_[target].energy += visual_config::kPulseIntensity;
      if (nodes_[target].energy > 1.0f) nodes_[target].energy = 1.0f;
    }
    pulseCountdown_ = 2.4f + randomUnit() * 3.6f;
  }

  for (uint8_t i = 0; i < connectionCount_; ++i) {
    Connection& edge = connections_[i];
    if (!edge.active) continue;
    if (edge.sourceNode >= nodeCount_ || edge.destinationNode >= nodeCount_ ||
        !nodes_[edge.sourceNode].active || !nodes_[edge.destinationNode].active) {
      edge.active = false;
      continue;
    }
    const float wave = 0.82f + 0.18f * sinf(sceneAge_ * 0.43f + edge.pulsePhase);
    const float nodeEnergy = 0.68f + 0.16f * (nodes_[edge.sourceNode].energy + nodes_[edge.destinationNode].energy);
    const float goal = edge.baseEnergy * wave * nodeEnergy;
    edge.energy += (goal - edge.energy) * (1.0f - expf(-dtSeconds * 1.4f));
  }

  for (uint8_t i = 0; i < particleCount_; ++i) {
    TravelingParticle& particle = particles_[i];
    if (!particle.active) continue;
    if (particle.connectionIndex >= connectionCount_ || !connections_[particle.connectionIndex].active) {
      particle.active = false;
      continue;
    }
    const Connection& edge = connections_[particle.connectionIndex];
    if (edge.sourceNode >= nodeCount_ || edge.destinationNode >= nodeCount_) {
      particle.active = false;
      continue;
    }
    particle.progress += particle.speed * dtSeconds;
    if (particle.progress >= 1.0f) particle.progress -= floorf(particle.progress);
  }
  rebuildCounts();
}

uint32_t ConstellationEngine::random32() {
  uint32_t x = randomState_;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  randomState_ = x ? x : visual_config::kRandomSeed;
  return randomState_;
}

float ConstellationEngine::randomUnit() {
  return (random32() & 0x00FFFFFFUL) / 16777216.0f;
}

void ConstellationEngine::addConnection(uint8_t source, uint8_t destination, float energy, float phase) {
  if (source >= nodeCount_ || destination >= nodeCount_ || source == destination ||
      connectionCount_ >= visual_config::kMaxConnections ||
      connectionCount_ >= visual_config::kInitialConnections) return;
  connections_[connectionCount_++] = {source, destination, energy, energy, phase, true};
}

void ConstellationEngine::rebuildCounts() {
  activeNodes_ = activeConnections_ = activeParticles_ = 0;
  for (uint8_t i = 0; i < nodeCount_; ++i) if (nodes_[i].active) ++activeNodes_;
  for (uint8_t i = 0; i < connectionCount_; ++i) if (connections_[i].active) ++activeConnections_;
  for (uint8_t i = 0; i < particleCount_; ++i) if (particles_[i].active) ++activeParticles_;
}
