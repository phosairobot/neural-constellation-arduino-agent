#pragma once

#include "VisualConfig.h"
#include <stdint.h>

typedef uint32_t NodeId;
typedef uint32_t ConnectionId;
constexpr NodeId kNoNodeId = 0;
constexpr ConnectionId kNoConnectionId = 0;
constexpr uint8_t kNoClusterId = 0xFF;

enum class NodeLayer : uint8_t { AMBIENT, OPERATIONAL };
enum class NodeRole : uint8_t { PRIMARY, SECONDARY, TOOL, BACKGROUND, SESSION };

struct VisualPosition { float x, y; };
struct VisualVelocity { float x, y; };

struct NodeSeed {
  VisualPosition position;
  VisualVelocity velocity;
  float radius;
  visual_config::RGB color;
  float energy;
  float pulsePhase;
  float baseEnergy;
  uint8_t paletteIndex;
  uint8_t clusterId;
  NodeId parentId;
  NodeRole role;
  NodeLayer layer;
};

struct StarNode {
  NodeId id;
  VisualPosition position;
  VisualVelocity velocity;
  float radius;
  visual_config::RGB color;
  float energy;
  float pulsePhase;
  float baseEnergy;
  float opacity;
  float fadeOutSeconds;
  float ageSeconds;
  float completedAgeSeconds;
  VisualPosition home;
  uint8_t paletteIndex;
  uint8_t clusterId;
  NodeId parentId;
  NodeRole role;
  NodeLayer layer;
  bool active;
  bool removing;
};

struct Connection {
  ConnectionId id;
  NodeId sourceNodeId;
  NodeId destinationNodeId;
  float energy;
  float baseEnergy;
  float pulsePhase;
  float restLength;
  float remainingLifetime;
  float lifetimeSeconds;
  float opacity;
  NodeLayer layer;
  bool temporary;
  bool active;
};

struct TravelingParticle {
  ConnectionId connectionId;
  float progress;
  float speed;
  visual_config::RGB color;
  bool active;
  bool oneShot;
};

struct GraphOperationStats {
  uint32_t nodesCreated = 0, connectionsCreated = 0, completed = 0, reclaimed = 0;
  uint32_t nodeCapacityRejected = 0, connectionCapacityRejected = 0;
  uint32_t minimumLifetimeProtected = 0;
};

class GraphEngine {
public:
  GraphEngine();
  void reset();

  NodeId addNode(const NodeSeed& seed, bool initiallyVisible = false);
  bool beginRemoveNode(NodeId id, float fadeSeconds);
  bool completeNode(NodeId id, float fadeSeconds);
  bool reclaimOldestCompleted();
  bool setParent(NodeId childId, NodeId parentId);
  ConnectionId addConnection(NodeId sourceId, NodeId destinationId,
                             float energy, float phase,
                             float temporarySeconds = 0.0f);
  bool removeConnection(ConnectionId id);
  void advanceLifetimes(float dtSeconds, float ambientFadeInSeconds,
                        float operationalFadeInSeconds);
  void advanceLifetimes(float dtSeconds, float fadeInSeconds) {
    advanceLifetimes(dtSeconds, fadeInSeconds, fadeInSeconds);
  }

  const StarNode* findNode(NodeId id) const;
  StarNode* findNode(NodeId id);
  const Connection* findConnection(ConnectionId id) const;
  Connection* findConnection(ConnectionId id);
  int16_t findNodeIndex(NodeId id) const;

  const StarNode* nodes() const { return nodes_; }
  StarNode* mutableNodes() { return nodes_; }
  const Connection* connections() const { return connections_; }
  Connection* mutableConnections() { return connections_; }
  uint8_t activeNodeCount() const;
  uint8_t activeNodeCount(NodeLayer layer) const;
  uint8_t activeConnectionCount() const;
  uint8_t activeConnectionCount(NodeLayer layer) const;
  uint8_t completedNodeCount() const;
  const GraphOperationStats& stats() const { return stats_; }

private:
  void eraseNode(StarNode& node);
  NodeId allocateNodeId();
  ConnectionId allocateConnectionId();
  bool hasConnection(NodeId sourceId, NodeId destinationId) const;

  StarNode nodes_[visual_config::kMaxNodes];
  Connection connections_[visual_config::kMaxConnections];
  NodeId nextNodeId_;
  ConnectionId nextConnectionId_;
  GraphOperationStats stats_{};
};
