#include "GraphEngine.h"
#include "PhysicsConfig.h"

#include <math.h>

GraphEngine::GraphEngine() : nextNodeId_(1), nextConnectionId_(1) {
  reset();
}

void GraphEngine::reset() {
  stats_ = GraphOperationStats{};
  for (uint8_t i = 0; i < visual_config::kMaxNodes; ++i) nodes_[i] = StarNode{};
  for (uint8_t i = 0; i < visual_config::kMaxConnections; ++i) connections_[i] = Connection{};
  nextNodeId_ = 1;
  nextConnectionId_ = 1;
}

NodeId GraphEngine::allocateNodeId() {
  for (uint8_t attempt = 0; attempt <= visual_config::kMaxNodes; ++attempt) {
    NodeId candidate = nextNodeId_++;
    if (candidate == kNoNodeId) candidate = nextNodeId_++;
    if (findNode(candidate) == nullptr) return candidate;
  }
  return kNoNodeId;
}

ConnectionId GraphEngine::allocateConnectionId() {
  for (uint8_t attempt = 0; attempt <= visual_config::kMaxConnections; ++attempt) {
    ConnectionId candidate = nextConnectionId_++;
    if (candidate == kNoConnectionId) candidate = nextConnectionId_++;
    if (findConnection(candidate) == nullptr) return candidate;
  }
  return kNoConnectionId;
}

NodeId GraphEngine::addNode(const NodeSeed& seed, bool initiallyVisible) {
  if (!isfinite(seed.position.x) || !isfinite(seed.position.y) ||
      !isfinite(seed.velocity.x) || !isfinite(seed.velocity.y) ||
      !isfinite(seed.radius) || !isfinite(seed.energy) || !isfinite(seed.baseEnergy) ||
      !isfinite(seed.pulsePhase) || seed.radius <= 0.0f ||
      seed.energy < 0.0f || seed.energy > 1.0f ||
      seed.baseEnergy < 0.0f || seed.baseEnergy > 1.0f ||
      static_cast<uint8_t>(seed.layer) > static_cast<uint8_t>(NodeLayer::OPERATIONAL))
    return kNoNodeId;
  if (seed.parentId != kNoNodeId) {
    const StarNode* parent = findNode(seed.parentId);
    if (parent == nullptr || parent->removing || parent->clusterId != seed.clusterId ||
        parent->layer != seed.layer) return kNoNodeId;
  }

  const uint8_t begin = seed.layer == NodeLayer::AMBIENT ? 0 : visual_config::kAmbientNodeCapacity;
  const uint8_t end = seed.layer == NodeLayer::AMBIENT ? visual_config::kAmbientNodeCapacity
                                                       : visual_config::kMaxNodes;
  bool freeSlot = false;
  for (uint8_t i = begin; i < end; ++i) if (!nodes_[i].active) freeSlot = true;
  if (!freeSlot && seed.layer == NodeLayer::OPERATIONAL) reclaimOldestCompleted();
  for (uint8_t i = begin; i < end; ++i) {
    if (nodes_[i].active) continue;
    const NodeId id = allocateNodeId();
    if (id == kNoNodeId) return kNoNodeId;
    nodes_[i] = {id, seed.position, seed.velocity, seed.radius, seed.color,
                 seed.energy, seed.pulsePhase, seed.baseEnergy,
                 initiallyVisible ? 1.0f : 0.0f, 0.0f, 0.0f, -1.0f, seed.position, seed.paletteIndex,
                 seed.clusterId, seed.parentId, seed.role, seed.layer, true, false};
    if (seed.layer == NodeLayer::OPERATIONAL) ++stats_.nodesCreated;
    return id;
  }
  if (seed.layer == NodeLayer::OPERATIONAL) ++stats_.nodeCapacityRejected;
  return kNoNodeId;
}

void GraphEngine::eraseNode(StarNode& node) {
  const NodeId id = node.id;
  for (auto& edge : connections_)
    if (edge.active && (edge.sourceNodeId == id || edge.destinationNodeId == id)) edge.active = false;
  for (auto& child : nodes_)
    if (child.active && child.parentId == id) child.parentId = node.parentId;
  node.active = false;
}

bool GraphEngine::completeNode(NodeId id, float fadeSeconds) {
  StarNode* node = findNode(id);
  if (!node || node->layer != NodeLayer::OPERATIONAL || node->removing ||
      !isfinite(fadeSeconds) || fadeSeconds <= 0) return false;
  node->completedAgeSeconds = 0;
  node->fadeOutSeconds = fadeSeconds;
  node->removing = true;
  ++stats_.completed;
  return true;
}

bool GraphEngine::reclaimOldestCompleted() {
  StarNode* oldest = nullptr;
  bool protectedHistory = false;
  for (auto& node : nodes_) {
    if (!node.active || node.layer != NodeLayer::OPERATIONAL || node.completedAgeSeconds < 0) continue;
    if (node.ageSeconds < visual_config::kMinimumActivitySeconds) {
      protectedHistory = true;
      continue;
    }
    if (!oldest || node.completedAgeSeconds > oldest->completedAgeSeconds ||
        (node.completedAgeSeconds == oldest->completedAgeSeconds && node.id < oldest->id)) oldest = &node;
  }
  if (!oldest) {
    if (protectedHistory) ++stats_.minimumLifetimeProtected;
    return false;
  }
  eraseNode(*oldest);
  ++stats_.reclaimed;
  return true;
}

bool GraphEngine::beginRemoveNode(NodeId id, float fadeSeconds) {
  StarNode* node = findNode(id);
  if (node == nullptr || node->removing) return false;
  if (!isfinite(fadeSeconds) || fadeSeconds <= 0.0f) fadeSeconds = 0.0f;
  if (node->layer == NodeLayer::OPERATIONAL && fadeSeconds > 0) return completeNode(id, fadeSeconds);

  for (uint8_t i = 0; i < visual_config::kMaxConnections; ++i) {
    Connection& edge = connections_[i];
    if (edge.active && (edge.sourceNodeId == id || edge.destinationNodeId == id)) edge.active = false;
  }
  for (uint8_t i = 0; i < visual_config::kMaxNodes; ++i) {
    StarNode& child = nodes_[i];
    if (child.active && child.parentId == id) child.parentId = node->parentId;
  }
  if (fadeSeconds == 0.0f) {
    eraseNode(*node);
    return true;
  }
  node->removing = true;
  node->fadeOutSeconds = fadeSeconds;
  return true;
}

bool GraphEngine::setParent(NodeId childId, NodeId parentId) {
  StarNode* child = findNode(childId);
  if (child == nullptr || child->removing || childId == parentId) return false;
  if (parentId == kNoNodeId) {
    child->parentId = kNoNodeId;
    return true;
  }
  const StarNode* parent = findNode(parentId);
  if (parent == nullptr || parent->removing || parent->clusterId != child->clusterId ||
      parent->layer != child->layer) return false;

  NodeId ancestorId = parentId;
  for (uint8_t depth = 0; ancestorId != kNoNodeId && depth < visual_config::kMaxNodes; ++depth) {
    if (ancestorId == childId) return false;
    const StarNode* ancestor = findNode(ancestorId);
    if (ancestor == nullptr) return false;
    ancestorId = ancestor->parentId;
  }
  if (ancestorId != kNoNodeId) return false;
  child->parentId = parentId;
  return true;
}

bool GraphEngine::hasConnection(NodeId sourceId, NodeId destinationId) const {
  for (uint8_t i = 0; i < visual_config::kMaxConnections; ++i) {
    const Connection& edge = connections_[i];
    if (!edge.active) continue;
    if ((edge.sourceNodeId == sourceId && edge.destinationNodeId == destinationId) ||
        (edge.sourceNodeId == destinationId && edge.destinationNodeId == sourceId)) return true;
  }
  return false;
}

ConnectionId GraphEngine::addConnection(NodeId sourceId, NodeId destinationId,
                                        float energy, float phase,
                                        float temporarySeconds) {
  const StarNode* source = findNode(sourceId);
  const StarNode* destination = findNode(destinationId);
  if (source == nullptr || destination == nullptr || sourceId == destinationId ||
      source->removing || destination->removing || !isfinite(energy) ||
      !isfinite(phase) || !isfinite(temporarySeconds) || energy < 0.0f || energy > 1.0f ||
      temporarySeconds < 0.0f || source->layer != destination->layer ||
      hasConnection(sourceId, destinationId)) return kNoConnectionId;
  const uint8_t begin = source->layer == NodeLayer::AMBIENT
                            ? 0 : visual_config::kAmbientConnectionCapacity;
  const uint8_t end = source->layer == NodeLayer::AMBIENT
                          ? visual_config::kAmbientConnectionCapacity
                          : visual_config::kMaxConnections;
  for (uint8_t i = begin; i < end; ++i) {
    if (connections_[i].active) continue;
    const ConnectionId id = allocateConnectionId();
    if (id == kNoConnectionId) return kNoConnectionId;
    const float dx = destination->position.x - source->position.x;
    const float dy = destination->position.y - source->position.y;
    const bool temporary = temporarySeconds > 0.0f;
    connections_[i] = {id, sourceId, destinationId, energy, energy, phase,
                       sqrtf(dx * dx + dy * dy), temporarySeconds, temporarySeconds,
                       temporary ? 0.0f : 1.0f, source->layer, temporary, true};
    if (source->layer == NodeLayer::OPERATIONAL) ++stats_.connectionsCreated;
    return id;
  }
  if (source->layer == NodeLayer::OPERATIONAL) ++stats_.connectionCapacityRejected;
  return kNoConnectionId;
}

bool GraphEngine::removeConnection(ConnectionId id) {
  Connection* edge = findConnection(id);
  if (edge == nullptr) return false;
  edge->active = false;
  return true;
}

void GraphEngine::advanceLifetimes(float dtSeconds, float ambientFadeInSeconds,
                                   float operationalFadeInSeconds) {
  if (!isfinite(dtSeconds) || dtSeconds <= 0.0f) return;
  if (!isfinite(ambientFadeInSeconds) || ambientFadeInSeconds <= 0.0f) ambientFadeInSeconds = 0.001f;
  if (!isfinite(operationalFadeInSeconds) || operationalFadeInSeconds <= 0.0f) operationalFadeInSeconds = 0.001f;
  for (uint8_t i = 0; i < visual_config::kMaxNodes; ++i) {
    StarNode& node = nodes_[i];
    if (!node.active) continue;
    node.ageSeconds += dtSeconds;
    if (node.layer == NodeLayer::OPERATIONAL) {
      const float birth = fminf(1.0f, node.ageSeconds / operationalFadeInSeconds);
      float envelope = 1.0f;
      if (node.completedAgeSeconds >= 0) {
        node.completedAgeSeconds += dtSeconds;
        const float minimumRemaining = fmaxf(0.0f, visual_config::kMinimumActivitySeconds -
            (node.ageSeconds - node.completedAgeSeconds));
        float phase = node.completedAgeSeconds - minimumRemaining;
        const float transition = fminf(1.0f, fmaxf(0.0f, phase / visual_config::kCompletionPulseSeconds));
        const float smooth = transition * transition * (3.0f - 2.0f * transition);
        envelope = 1.0f - (1.0f - visual_config::kVisualMemoryBrightness) * smooth;
        phase -= visual_config::kCompletionPulseSeconds + visual_config::kVisualMemorySeconds;
        if (phase > 0) {
          const float t = fminf(1.0f, phase / node.fadeOutSeconds);
          envelope = visual_config::kVisualMemoryBrightness * (1.0f - t*t*(3.0f-2.0f*t));
        }
      }
      node.opacity = birth * envelope;
      continue;
    }
    if (node.removing) {
      node.opacity -= dtSeconds / node.fadeOutSeconds;
      if (node.opacity <= 0.0f) {
        node.opacity = 0.0f;
        node.active = false;
        node.removing = false;
      }
    } else if (node.opacity < 1.0f) {
      const float fadeIn = dtSeconds / (node.layer == NodeLayer::AMBIENT
          ? ambientFadeInSeconds : operationalFadeInSeconds);
      node.opacity += fadeIn;
      if (node.opacity > 1.0f) node.opacity = 1.0f;
    }
  }
  // Parents outlive retained children so their original relationship stays drawable.
  for (uint8_t depth = 0; depth < visual_config::kMaxNodes; ++depth) {
    bool changed = false;
    for (auto& child : nodes_) {
      if (!child.active || child.layer != NodeLayer::OPERATIONAL) continue;
      StarNode* parent = findNode(child.parentId);
      if (parent && parent->completedAgeSeconds >= 0 && parent->opacity < child.opacity) {
        parent->opacity = child.opacity; changed = true;
      }
    }
    if (!changed) break;
  }
  for (auto& node : nodes_) {
    if (!node.active || node.layer != NodeLayer::OPERATIONAL || node.completedAgeSeconds < 0 || node.opacity > 0) continue;
    bool hasChild = false;
    for (const auto& child : nodes_) if (child.active && child.parentId == node.id) hasChild = true;
    if (!hasChild) eraseNode(node);
  }
  for (uint8_t i = 0; i < visual_config::kMaxConnections; ++i) {
    Connection& edge = connections_[i];
    if (!edge.active || !edge.temporary) continue;
    edge.remainingLifetime -= dtSeconds;
    if (edge.remainingLifetime <= 0.0f) {
      edge.opacity = 0.0f;
      edge.active = false;
      continue;
    }
    const float age = edge.lifetimeSeconds - edge.remainingLifetime;
    if (age < physics_config::kTemporaryConnectionFadeInSeconds) {
      edge.opacity = age / physics_config::kTemporaryConnectionFadeInSeconds;
    } else if (edge.remainingLifetime < physics_config::kTemporaryConnectionFadeOutSeconds) {
      edge.opacity = edge.remainingLifetime / physics_config::kTemporaryConnectionFadeOutSeconds;
    } else {
      edge.opacity = 1.0f;
    }
  }
}

const StarNode* GraphEngine::findNode(NodeId id) const {
  if (id == kNoNodeId) return nullptr;
  for (uint8_t i = 0; i < visual_config::kMaxNodes; ++i)
    if (nodes_[i].active && nodes_[i].id == id) return &nodes_[i];
  return nullptr;
}

StarNode* GraphEngine::findNode(NodeId id) {
  return const_cast<StarNode*>(static_cast<const GraphEngine*>(this)->findNode(id));
}

const Connection* GraphEngine::findConnection(ConnectionId id) const {
  if (id == kNoConnectionId) return nullptr;
  for (uint8_t i = 0; i < visual_config::kMaxConnections; ++i)
    if (connections_[i].active && connections_[i].id == id) return &connections_[i];
  return nullptr;
}

Connection* GraphEngine::findConnection(ConnectionId id) {
  return const_cast<Connection*>(static_cast<const GraphEngine*>(this)->findConnection(id));
}

int16_t GraphEngine::findNodeIndex(NodeId id) const {
  if (id == kNoNodeId) return -1;
  for (uint8_t i = 0; i < visual_config::kMaxNodes; ++i)
    if (nodes_[i].active && nodes_[i].id == id) return i;
  return -1;
}

uint8_t GraphEngine::activeNodeCount() const {
  uint8_t count = 0;
  for (uint8_t i = 0; i < visual_config::kMaxNodes; ++i) if (nodes_[i].active) ++count;
  return count;
}

uint8_t GraphEngine::completedNodeCount() const {
  uint8_t count = 0;
  for (const auto& node : nodes_)
    if (node.active && node.layer == NodeLayer::OPERATIONAL && node.completedAgeSeconds >= 0) ++count;
  return count;
}

uint8_t GraphEngine::activeNodeCount(NodeLayer layer) const {
  uint8_t count = 0;
  for (uint8_t i = 0; i < visual_config::kMaxNodes; ++i)
    if (nodes_[i].active && nodes_[i].layer == layer) ++count;
  return count;
}

uint8_t GraphEngine::activeConnectionCount() const {
  uint8_t count = 0;
  for (uint8_t i = 0; i < visual_config::kMaxConnections; ++i) if (connections_[i].active) ++count;
  return count;
}

uint8_t GraphEngine::activeConnectionCount(NodeLayer layer) const {
  uint8_t count = 0;
  for (uint8_t i = 0; i < visual_config::kMaxConnections; ++i)
    if (connections_[i].active && connections_[i].layer == layer) ++count;
  return count;
}
