#pragma once

#include "VisualConfig.h"
#include <stdint.h>

struct VisualPosition { float x, y; };
struct VisualVelocity { float x, y; };

struct StarNode {
  VisualPosition position;
  VisualVelocity velocity;
  float radius;
  visual_config::RGB color;
  float energy;
  float pulsePhase;
  float baseEnergy;
  uint8_t paletteIndex;
  bool active;
};

struct Connection {
  uint8_t sourceNode;
  uint8_t destinationNode;
  float energy;
  float baseEnergy;
  float pulsePhase;
  bool active;
};

struct TravelingParticle {
  uint8_t connectionIndex;
  float progress;
  float speed;
  visual_config::RGB color;
  bool active;
};

class ConstellationEngine {
public:
  void begin(uint32_t seed = visual_config::kRandomSeed);
  void update(float dtSeconds);

  const StarNode* nodes() const { return nodes_; }
  const Connection* connections() const { return connections_; }
  const TravelingParticle* particles() const { return particles_; }
  uint8_t nodeCount() const { return nodeCount_; }
  uint8_t connectionCount() const { return connectionCount_; }
  uint8_t particleCount() const { return particleCount_; }
  uint8_t activeNodeCount() const { return activeNodes_; }
  uint8_t activeConnectionCount() const { return activeConnections_; }
  uint8_t activeParticleCount() const { return activeParticles_; }

private:
  uint32_t random32();
  float randomUnit();
  void addConnection(uint8_t source, uint8_t destination, float energy, float phase);
  void rebuildCounts();

  StarNode nodes_[visual_config::kMaxNodes]{};
  Connection connections_[visual_config::kMaxConnections]{};
  TravelingParticle particles_[visual_config::kMaxParticles]{};
  uint8_t nodeCount_ = 0;
  uint8_t connectionCount_ = 0;
  uint8_t particleCount_ = 0;
  uint8_t activeNodes_ = 0;
  uint8_t activeConnections_ = 0;
  uint8_t activeParticles_ = 0;
  uint32_t randomState_ = visual_config::kRandomSeed;
  float pulseCountdown_ = 3.0f;
  float sceneAge_ = 0.0f;
};
