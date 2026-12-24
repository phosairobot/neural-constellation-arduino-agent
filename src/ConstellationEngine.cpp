#include "ConstellationEngine.h"

#include "PhysicsConfig.h"
#include <math.h>

namespace {
static_assert(visual_config::kGraphNodes + visual_config::kAmbientStars <=
              visual_config::kAmbientNodeCapacity,
              "Initial visual node count must fit its fixed array");
static_assert(visual_config::kInitialConnections <= visual_config::kAmbientConnectionCapacity,
              "Initial visual connections must fit their fixed array");
static_assert(visual_config::kInitialParticles <= visual_config::kMaxParticles,
              "Initial particles must fit their fixed array");
constexpr float kPi = 3.14159265358979323846f;
const float kLocalX[5] = {-18.0f, 12.0f, 21.0f, -1.0f, -20.0f};
const float kLocalY[5] = {-8.0f, -17.0f, 4.0f, 19.0f, 6.0f};
const float kGroupX[3] = {66.0f, 160.0f, 254.0f};
const float kGroupY[3] = {82.0f, 158.0f, 82.0f};

uint8_t choosePaletteIndex(uint8_t preferred, uint8_t nodeIndex) {
  if (visual_config::kWarmAccentFrequency != 0 &&
      (nodeIndex + 1U) % visual_config::kWarmAccentFrequency == 0) {
    if (visual_config::kActivePalettePreset == visual_config::PalettePreset::DEEP_SPACE)
      return ((nodeIndex / visual_config::kWarmAccentFrequency) & 1U) ? 3 : 1;
    return 3;
  }
  return preferred;
}
}

void ConstellationEngine::begin(uint32_t seed) {
  graph_.reset();
  lastSemanticColor_ = {};
  effectStats_ = VisualEffectStats{};
  physics_.reset();
  for (uint8_t i = 0; i < visual_config::kMaxParticles; ++i) particles_[i] = TravelingParticle{};
  for (uint8_t i = 0; i < visual_config::kMaximumSemanticEffects; ++i) effects_[i] = SemanticEffect{};
  for (uint8_t i = 0; i < 3; ++i) clusterRoots_[i] = kNoNodeId;
  particleCount_ = 0;
  physicsAccumulator_ = 0.0f;
  randomState_ = seed ? seed : visual_config::kRandomSeed;
  sceneAge_ = 0.0f;
  pulseCountdown_ = 2.2f + randomUnit() * 2.3f;
  nextDemoOperation_ = physics_config::kDemoOperationMinimumSeconds +
                       randomUnit() * physics_config::kDemoOperationJitterSeconds;
  demoDynamicNodeId_ = kNoNodeId;
  demoGraphOperations_ = 0;

  NodeId initialIds[visual_config::kGraphNodes + visual_config::kAmbientStars]{};
  uint8_t initialNodeIndex = 0;
  for (uint8_t group = 0; group < 3; ++group) {
    for (uint8_t local = 0; local < 5; ++local) {
      const uint8_t preferred = static_cast<uint8_t>((group + local / 2 + (random32() & 1U)) % 3U);
      const uint8_t palette = choosePaletteIndex(preferred, initialNodeIndex);
      const float jitterX = (randomUnit() - 0.5f) * 7.0f;
      const float jitterY = (randomUnit() - 0.5f) * 7.0f;
      const float drift = visual_config::kMovementSpeed * visual_config::kAmbientMotionSpeed *
                          (0.32f + randomUnit() * 0.42f);
      const float angle = randomUnit() * 2.0f * kPi;
      NodeSeed seedNode = {
        {kGroupX[group] + kLocalX[local] + jitterX, kGroupY[group] + kLocalY[local] + jitterY},
        {cosf(angle) * drift, sinf(angle) * drift},
        0.8f + randomUnit() * 0.65f,
        visual_config::ambientColor(palette),
        0.20f + randomUnit() * 0.12f,
        randomUnit() * 2.0f * kPi,
        0.18f + randomUnit() * 0.10f,
        palette,
        group,
        kNoNodeId,
        local == 2 ? NodeRole::PRIMARY : NodeRole::SECONDARY,
        NodeLayer::AMBIENT
      };
      const NodeId id = graph_.addNode(seedNode, true);
      initialIds[initialNodeIndex++] = id;
      if (local == 2) clusterRoots_[group] = id;
    }
  }

  for (uint8_t group = 0; group < 3; ++group) {
    const uint8_t first = group * 5;
    for (uint8_t local = 0; local < 5; ++local) {
      if (local != 2) graph_.setParent(initialIds[first + local], clusterRoots_[group]);
    }
  }

  // Unconnected field stars keep the existing scene count and visual spacing.
  for (uint8_t i = 0; i < visual_config::kAmbientStars; ++i) {
    const uint8_t preferred = static_cast<uint8_t>((i + 2U) % 3U);
    const uint8_t palette = choosePaletteIndex(preferred, initialNodeIndex);
    const float angle = randomUnit() * 2.0f * kPi;
    const float speed = visual_config::kMovementSpeed * visual_config::kAmbientMotionSpeed *
                        (0.08f + randomUnit() * 0.14f);
    const float energy = 0.12f + randomUnit() * 0.12f;
    NodeSeed seedNode = {
      {20.0f + randomUnit() * 280.0f, 18.0f + randomUnit() * 204.0f},
      {cosf(angle) * speed, sinf(angle) * speed},
      0.7f + randomUnit() * 0.35f,
      visual_config::ambientColor(palette),
      energy,
      randomUnit() * 2.0f * kPi,
      energy,
      palette,
      kNoClusterId,
      kNoNodeId,
      NodeRole::BACKGROUND,
      NodeLayer::AMBIENT
    };
    initialIds[initialNodeIndex] = graph_.addNode(seedNode, true);
    ++initialNodeIndex;
  }

  // Preserve the original five-node constellation links and quiet bridges.
  for (uint8_t group = 0; group < 3; ++group) {
    const uint8_t first = group * 5;
    for (uint8_t local = 0; local < 5; ++local) {
      graph_.addConnection(initialIds[first + local], initialIds[first + ((local + 1) % 5)],
                           0.52f + randomUnit() * 0.18f, randomUnit() * 2.0f * kPi);
    }
    graph_.addConnection(initialIds[first], initialIds[first + 2], 0.40f,
                         randomUnit() * 2.0f * kPi);
  }
  graph_.addConnection(initialIds[2], initialIds[7], 0.40f, randomUnit() * 2.0f * kPi);
  graph_.addConnection(initialIds[7], initialIds[12], 0.36f, randomUnit() * 2.0f * kPi);

  particleCount_ = visual_config::kInitialParticles;
  for (uint8_t i = 0; i < particleCount_; ++i) {
    const Connection& edge = graph_.connections()[i * 2];
    particles_[i] = {edge.id, i / float(particleCount_), visual_config::kParticleSpeed,
                     visual_config::ambientColor(i), true, false};
  }
}

void ConstellationEngine::update(float elapsedSeconds) {
  if (!isfinite(elapsedSeconds) || elapsedSeconds <= 0.0f) return;
  if (elapsedSeconds > physics_config::kMaximumInputDeltaSeconds)
    elapsedSeconds = physics_config::kMaximumInputDeltaSeconds;
  physicsAccumulator_ += elapsedSeconds;
  uint8_t steps = 0;
  while (physicsAccumulator_ >= physics_config::kStepSeconds &&
         steps < physics_config::kMaxCatchUpSteps) {
    fixedUpdate();
    physicsAccumulator_ -= physics_config::kStepSeconds;
    ++steps;
  }
  if (physicsAccumulator_ >= physics_config::kStepSeconds) {
    const uint32_t dropped = static_cast<uint32_t>(physicsAccumulator_ / physics_config::kStepSeconds);
    physics_.recordDroppedSteps(dropped);
    physicsAccumulator_ -= dropped * physics_config::kStepSeconds;
  }
}

void ConstellationEngine::fixedUpdate() {
  const float dt = physics_config::kStepSeconds;
  sceneAge_ += dt;
  graph_.advanceLifetimes(dt, physics_config::kFadeInSeconds,
                          visual_config::kOperationalBirthDurationSeconds);

  for (uint8_t i = 0; i < visual_config::kMaximumSemanticEffects; ++i) {
    SemanticEffect& effect = effects_[i];
    if (!effect.active) continue;
    effect.ageSeconds += dt;
    if (effect.ageSeconds >= effect.durationSeconds || graph_.findNode(effect.nodeId) == nullptr)
      effect.active = false;
  }

  pulseCountdown_ -= dt;
  if (pulseCountdown_ <= 0.0f) {
    const uint8_t target = static_cast<uint8_t>(random32() % visual_config::kGraphNodes);
    StarNode* node = graph_.findNode(graph_.nodes()[target].id);
    if (node != nullptr && !node->removing) {
      node->energy += visual_config::kAmbientPulseIntensity;
      if (node->energy > 1.0f) node->energy = 1.0f;
    }
    pulseCountdown_ = 2.4f + randomUnit() * 3.6f;
  }

  if (sceneAge_ >= nextDemoOperation_) scheduleDemoGraphChange();
  physics_.step(graph_, dt, sceneAge_);

  for (uint8_t i = 0; i < particleCount_; ++i) {
    TravelingParticle& particle = particles_[i];
    if (!particle.active) continue;
    const Connection* edge = graph_.findConnection(particle.connectionId);
    if (edge == nullptr || graph_.findNode(edge->sourceNodeId) == nullptr ||
        graph_.findNode(edge->destinationNodeId) == nullptr) {
      particle.active = false;
      continue;
    }
    particle.progress += particle.speed * dt;
    if (particle.progress >= 1.0f) {
      if (particle.oneShot) particle.active = false;
      else particle.progress -= floorf(particle.progress);
    }
  }
}

void ConstellationEngine::scheduleDemoGraphChange() {
  if (demoDynamicNodeId_ != kNoNodeId) {
    const StarNode* dynamicNode = graph_.findNode(demoDynamicNodeId_);
    if (dynamicNode != nullptr && !dynamicNode->removing &&
        graph_.beginRemoveNode(demoDynamicNodeId_, physics_config::kFadeOutSeconds))
      ++demoGraphOperations_;
    demoDynamicNodeId_ = kNoNodeId;
  } else if (graph_.activeNodeCount(NodeLayer::AMBIENT) < physics_config::kMaximumDemoNodes) {
    const uint8_t cluster = static_cast<uint8_t>(random32() % 3U);
    const StarNode* parent = graph_.findNode(clusterRoots_[cluster]);
    if (parent != nullptr) {
      const uint8_t palette = static_cast<uint8_t>(random32() % 3U);
      NodeSeed seedNode = {
        {parent->position.x + (randomUnit() - 0.5f) * 30.0f,
         parent->position.y + (randomUnit() - 0.5f) * 26.0f},
        {(randomUnit() - 0.5f) * 0.6f, (randomUnit() - 0.5f) * 0.6f},
        visual_config::kAmbientStarRadius, visual_config::ambientColor(palette), 0.20f,
        randomUnit() * 2.0f * kPi,
        0.20f, palette, cluster, clusterRoots_[cluster], NodeRole::SECONDARY,
        NodeLayer::AMBIENT
      };
      const NodeId dynamicId = graph_.addNode(seedNode, false);
      if (dynamicId != kNoNodeId) {
        const ConnectionId connectionId = graph_.addConnection(
            clusterRoots_[cluster], dynamicId, 0.34f, randomUnit() * 2.0f * kPi,
            physics_config::kDemoTemporaryConnectionSeconds);
        if (connectionId != kNoConnectionId) {
          demoDynamicNodeId_ = dynamicId;
          ++demoGraphOperations_;
        }
        else graph_.beginRemoveNode(dynamicId, 0.0f);
      }
    }
  }
  nextDemoOperation_ = sceneAge_ + physics_config::kDemoOperationMinimumSeconds +
                       randomUnit() * physics_config::kDemoOperationJitterSeconds;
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

uint8_t ConstellationEngine::activeParticleCount() const {
  uint8_t count = 0;
  for (uint8_t i = 0; i < particleCount_; ++i) if (particles_[i].active) ++count;
  return count;
}

bool ConstellationEngine::emitOperationalParticle(ConnectionId connection,
                                                   visual_config::RGB color) {
  const Connection* edge = graph_.findConnection(connection);
  if (edge == nullptr || edge->layer != NodeLayer::OPERATIONAL) return false;
  const auto* destination = graph_.findNode(edge->destinationNodeId);
  if (!destination || destination->removing) return false;
  for (uint8_t i = 0; i < visual_config::kMaxParticles; ++i) {
    if (particles_[i].active) continue;
    particles_[i] = {connection, 0.0f, visual_config::kParticleSpeed * 1.8f,
                     color, true, true};
    if (particleCount_ <= i) particleCount_ = i + 1U;
    ++effectStats_.particlesEmitted;
    return true;
  }
  ++effectStats_.particlesCapacityDropped;
  return false;
}

bool ConstellationEngine::triggerSemanticEffect(NodeId node, visual_config::RGB color,
                                                 float intensity, float durationSeconds) {
  const StarNode* target = graph_.findNode(node);
  if (target == nullptr || target->layer != NodeLayer::OPERATIONAL ||
      !isfinite(intensity) || !isfinite(durationSeconds) || intensity <= 0.0f ||
      durationSeconds <= 0.0f) return false;
  uint8_t selected = 0;
  float oldest = -1.0f;
  for (uint8_t i = 0; i < visual_config::kMaximumSemanticEffects; ++i) {
    if (!effects_[i].active) { selected = i; oldest = -1.0f; break; }
    if (effects_[i].ageSeconds > oldest) { oldest = effects_[i].ageSeconds; selected = i; }
  }
  lastSemanticColor_ = color;
  if (effects_[selected].active) ++effectStats_.replaced;
  ++effectStats_.applied;
  effects_[selected] = {node, color, intensity > 1.0f ? 1.0f : intensity,
                        0.0f, durationSeconds, true};
  return true;
}

uint8_t ConstellationEngine::activeSemanticEffectCount() const {
  uint8_t count = 0;
  for (uint8_t i = 0; i < visual_config::kMaximumSemanticEffects; ++i)
    if (effects_[i].active) ++count;
  return count;
}
