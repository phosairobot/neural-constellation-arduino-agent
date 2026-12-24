#pragma once

#include "GraphEngine.h"
#include "PhysicsEngine.h"

struct SemanticEffect {
  NodeId nodeId;
  visual_config::RGB color;
  float intensity;
  float ageSeconds;
  float durationSeconds;
  bool active;
};

struct VisualEffectStats {
  uint32_t applied = 0, replaced = 0, particlesEmitted = 0, particlesCapacityDropped = 0;
};

class ConstellationEngine {
public:
  void begin(uint32_t seed = visual_config::kRandomSeed);
  void update(float elapsedSeconds);

  const StarNode* nodes() const { return graph_.nodes(); }
  const Connection* connections() const { return graph_.connections(); }
  const TravelingParticle* particles() const { return particles_; }
  GraphEngine& graph() { return graph_; }
  const GraphEngine& graph() const { return graph_; }
  const PhysicsStepStats& physicsStats() const { return physics_.stats(); }
  uint8_t nodeCount() const { return visual_config::kMaxNodes; }
  uint8_t connectionCount() const { return visual_config::kMaxConnections; }
  uint8_t particleCount() const { return particleCount_; }
  uint8_t activeNodeCount() const { return graph_.activeNodeCount(); }
  uint8_t activeNodeCount(NodeLayer layer) const { return graph_.activeNodeCount(layer); }
  uint8_t activeConnectionCount() const { return graph_.activeConnectionCount(); }
  uint8_t activeConnectionCount(NodeLayer layer) const { return graph_.activeConnectionCount(layer); }
  uint8_t activeParticleCount() const;
  uint8_t activeSemanticEffectCount() const;
  visual_config::RGB lastSemanticColor() const { return lastSemanticColor_; }
  const SemanticEffect* semanticEffects() const { return effects_; }
  bool emitOperationalParticle(ConnectionId connection, visual_config::RGB color);
  bool triggerSemanticEffect(NodeId node, visual_config::RGB color, float intensity,
                             float durationSeconds);
  uint32_t demoGraphOperations() const { return demoGraphOperations_; }
  const VisualEffectStats& effectStats() const { return effectStats_; }

private:
  visual_config::RGB lastSemanticColor_{};
  VisualEffectStats effectStats_{};
  void fixedUpdate();
  void scheduleDemoGraphChange();
  uint32_t random32();
  float randomUnit();

  GraphEngine graph_;
  PhysicsEngine physics_;
  TravelingParticle particles_[visual_config::kMaxParticles]{};
  SemanticEffect effects_[visual_config::kMaximumSemanticEffects]{};
  NodeId clusterRoots_[3]{};
  NodeId demoDynamicNodeId_ = kNoNodeId;
  uint8_t particleCount_ = 0;
  uint32_t randomState_ = visual_config::kRandomSeed;
  float physicsAccumulator_ = 0.0f;
  float pulseCountdown_ = 3.0f;
  float sceneAge_ = 0.0f;
  float nextDemoOperation_ = 10.0f;
  uint32_t demoGraphOperations_ = 0;
};
