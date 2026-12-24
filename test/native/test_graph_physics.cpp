#include "ConstellationEngine.h"
#include "EventEngine.h"
#include "PhysicsConfig.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

namespace {
NodeSeed makeSeed(float x, float y, uint8_t cluster = 0, NodeId parent = kNoNodeId,
                  NodeLayer layer = NodeLayer::AMBIENT) {
  NodeSeed seed = {{x, y}, {0.0f, 0.0f}, 1.0f, {40, 120, 255}, 0.5f,
                   0.0f, 0.25f, 0, cluster, parent, NodeRole::SECONDARY, layer};
  return seed;
}

void testNodeCapacityAndStableIds() {
  GraphEngine graph;
  NodeId ids[visual_config::kMaxNodes]{};
  for (uint8_t i = 0; i < visual_config::kMaxNodes; ++i) {
    const NodeLayer layer = i < visual_config::kAmbientNodeCapacity
                                ? NodeLayer::AMBIENT : NodeLayer::OPERATIONAL;
    ids[i] = graph.addNode(makeSeed(20.0f + i, 30.0f, 0, kNoNodeId, layer));
    assert(ids[i] != kNoNodeId);
    for (uint8_t j = 0; j < i; ++j) assert(ids[i] != ids[j]);
  }
  assert(graph.activeNodeCount() == visual_config::kMaxNodes);
  assert(graph.addNode(makeSeed(50.0f, 50.0f)) == kNoNodeId);
  assert(graph.beginRemoveNode(ids[4], 0.0f));
  const NodeId replacement = graph.addNode(makeSeed(70.0f, 70.0f, 0, kNoNodeId,
                                                      NodeLayer::AMBIENT));
  assert(replacement != kNoNodeId && replacement != ids[4]);
  assert(graph.findNode(ids[4]) == nullptr);
}

void testConnectionCapacityAndReferences() {
  GraphEngine graph;
  NodeId ids[visual_config::kMaxNodes]{};
  for (uint8_t i = 0; i < visual_config::kMaxNodes; ++i) {
    const NodeLayer layer = i < visual_config::kAmbientNodeCapacity
                                ? NodeLayer::AMBIENT : NodeLayer::OPERATIONAL;
    ids[i] = graph.addNode(makeSeed(30.0f + i, 50.0f, 0, kNoNodeId, layer));
  }
  uint8_t created = 0;
  ConnectionId first = kNoConnectionId;
  ConnectionId firstOperational = kNoConnectionId;
  for (uint8_t i = 0; i < visual_config::kMaxNodes && created < visual_config::kMaxConnections; ++i) {
    for (uint8_t j = static_cast<uint8_t>(i + 1); j < visual_config::kMaxNodes && created < visual_config::kMaxConnections; ++j) {
      const ConnectionId id = graph.addConnection(ids[i], ids[j], 0.4f, 0.0f);
      if (id == kNoConnectionId) continue; // Cross-layer links are deliberately rejected.
      if (first == kNoConnectionId) first = id;
      if (ids[i] == ids[visual_config::kAmbientNodeCapacity] &&
          firstOperational == kNoConnectionId) firstOperational = id;
      ++created;
    }
  }
  assert(created == visual_config::kMaxConnections);
  assert(graph.activeConnectionCount() == visual_config::kMaxConnections);
  assert(graph.addConnection(ids[0], ids[visual_config::kMaxNodes - 1], 0.4f, 0.0f) == kNoConnectionId);
  assert(graph.addConnection(ids[0], ids[0], 0.4f, 0.0f) == kNoConnectionId);
  assert(graph.addConnection(999999U, ids[0], 0.4f, 0.0f) == kNoConnectionId);
  assert(graph.addConnection(ids[2], ids[3], 0.4f, 0.0f, -1.0f) == kNoConnectionId);
  assert(graph.removeConnection(first));
  assert(graph.findConnection(first) == nullptr);
  const ConnectionId temporary = graph.addConnection(ids[0], ids[1], 0.3f, 0.0f, 0.05f);
  assert(temporary != kNoConnectionId);
  graph.advanceLifetimes(0.06f, physics_config::kFadeInSeconds);
  assert(graph.findConnection(temporary) == nullptr);
  assert(graph.removeConnection(firstOperational));
  const ConnectionId fading = graph.addConnection(ids[visual_config::kMaxNodes - 2],
                                                   ids[visual_config::kMaxNodes - 1],
                                                   0.3f, 0.0f, 2.0f);
  assert(fading != kNoConnectionId);
  graph.advanceLifetimes(0.4f, physics_config::kFadeInSeconds);
  assert(graph.findConnection(fading)->opacity > 0.0f && graph.findConnection(fading)->opacity < 1.0f);
  graph.advanceLifetimes(1.3f, physics_config::kFadeInSeconds);
  assert(graph.findConnection(fading)->opacity > 0.0f && graph.findConnection(fading)->opacity < 1.0f);
  graph.advanceLifetimes(0.31f, physics_config::kFadeInSeconds);
  assert(graph.findConnection(fading) == nullptr);
}

void testRemovalCleanupParentAndFade() {
  GraphEngine graph;
  const NodeId parent = graph.addNode(makeSeed(40.0f, 40.0f, 1), true);
  const NodeId child = graph.addNode(makeSeed(55.0f, 45.0f, 1, parent), true);
  const NodeId peer = graph.addNode(makeSeed(60.0f, 65.0f, 1), true);
  assert(parent && child && peer);
  assert(graph.setParent(peer, child));
  assert(!graph.setParent(parent, peer)); // reject a cycle
  assert(!graph.setParent(child, 123456U));
  const ConnectionId edgeA = graph.addConnection(parent, child, 0.5f, 0.0f);
  const ConnectionId edgeB = graph.addConnection(child, peer, 0.5f, 0.0f);
  assert(edgeA && edgeB);
  assert(graph.beginRemoveNode(child, 1.0f));
  assert(graph.findConnection(edgeA) == nullptr && graph.findConnection(edgeB) == nullptr);
  assert(graph.findNode(peer)->parentId == parent);
  assert(graph.findNode(child)->removing);
  graph.advanceLifetimes(0.5f, physics_config::kFadeInSeconds);
  assert(graph.findNode(child)->opacity < 1.0f && graph.findNode(child)->opacity > 0.0f);
  graph.advanceLifetimes(0.6f, physics_config::kFadeInSeconds);
  assert(graph.findNode(child) == nullptr);
}

void testPhysicsStabilityAndCatchUp() {
  ConstellationEngine constellation;
  constellation.begin(0x12345678U);
  assert(constellation.activeNodeCount(NodeLayer::AMBIENT) ==
         visual_config::kGraphNodes + visual_config::kAmbientStars);
  assert(constellation.activeNodeCount(NodeLayer::OPERATIONAL) == 0);
  EventEngine events(constellation);
  assert(events.process({1, EventKind::SESSION_STARTED, 1, 0, 0, 0, ToolCategory::OTHER}));
  assert(events.process({2, EventKind::AGENT_STARTED, 1, 2, 0, 0, ToolCategory::OTHER}));
  assert(constellation.activeParticleCount() == visual_config::kInitialParticles + 1);
  const ConnectionId removedConnection = constellation.particles()[visual_config::kInitialParticles].connectionId;
  assert(constellation.graph().removeConnection(removedConnection));
  constellation.update(1.0f / 30.0f);
  bool particleStillReferencesRemovedConnection = false;
  for (uint8_t i = 0; i < constellation.particleCount(); ++i)
    if (constellation.particles()[i].active &&
        constellation.particles()[i].connectionId == removedConnection)
      particleStillReferencesRemovedConnection = true;
  assert(!particleStillReferencesRemovedConnection);

  constellation.begin(0x12345678U);
  const uint8_t initialNodes = constellation.activeNodeCount();
  assert(initialNodes == visual_config::kGraphNodes + visual_config::kAmbientStars);
  const uint32_t simulationFrames = 18000; // ten minutes at 30 Hz
  for (uint32_t i = 0; i < simulationFrames; ++i) constellation.update(1.0f / 30.0f);
  assert(constellation.physicsStats().completedSteps == simulationFrames);
  assert(constellation.physicsStats().droppedCatchUpSteps == 0);
  assert(constellation.demoGraphOperations() >= 20);
  assert(constellation.activeNodeCount(NodeLayer::AMBIENT) >= initialNodes);
  assert(constellation.activeNodeCount(NodeLayer::AMBIENT) <= physics_config::kMaximumDemoNodes);
  assert(constellation.activeNodeCount(NodeLayer::OPERATIONAL) == 0);
  const StarNode* nodes = constellation.nodes();
  for (uint8_t i = 0; i < constellation.nodeCount(); ++i) {
    if (!nodes[i].active) continue;
    assert(isfinite(nodes[i].position.x) && isfinite(nodes[i].position.y));
    assert(isfinite(nodes[i].velocity.x) && isfinite(nodes[i].velocity.y));
    assert(nodes[i].position.x >= 10.0f && nodes[i].position.x <= 310.0f);
    assert(nodes[i].position.y >= 10.0f && nodes[i].position.y <= 230.0f);
    assert(nodes[i].energy >= 0.0f && nodes[i].energy <= 1.0f);
    const float speed = sqrtf(nodes[i].velocity.x * nodes[i].velocity.x +
                              nodes[i].velocity.y * nodes[i].velocity.y);
    assert(speed <= physics_config::kMaximumVelocity + 0.001f);
  }
  const Connection* connections = constellation.connections();
  for (uint8_t i = 0; i < constellation.connectionCount(); ++i) {
    if (!connections[i].active) continue;
    assert(constellation.graph().findNode(connections[i].sourceNodeId) != nullptr);
    assert(constellation.graph().findNode(connections[i].destinationNodeId) != nullptr);
  }
  const TravelingParticle* particles = constellation.particles();
  for (uint8_t i = 0; i < constellation.particleCount(); ++i) {
    if (!particles[i].active) continue;
    assert(constellation.graph().findConnection(particles[i].connectionId) != nullptr);
  }

  constellation.update(0.25f);
  assert(constellation.physicsStats().droppedCatchUpSteps > 0);
}

void testDeterministicReplay() {
  ConstellationEngine first;
  ConstellationEngine second;
  first.begin(0x0BADCAFEU);
  second.begin(0x0BADCAFEU);
  for (uint16_t i = 0; i < 900; ++i) {
    first.update(1.0f / 30.0f);
    second.update(1.0f / 30.0f);
  }
  const StarNode* a = first.nodes();
  const StarNode* b = second.nodes();
  for (uint8_t i = 0; i < first.nodeCount(); ++i) {
    assert(a[i].id == b[i].id);
    assert(a[i].active == b[i].active);
    if (a[i].active) {
      assert(a[i].position.x == b[i].position.x);
      assert(a[i].position.y == b[i].position.y);
      assert(a[i].opacity == b[i].opacity);
    }
  }
  assert(first.demoGraphOperations() == second.demoGraphOperations());
}
}

int main() {
  testNodeCapacityAndStableIds();
  testConnectionCapacityAndReferences();
  testRemovalCleanupParentAndFade();
  testPhysicsStabilityAndCatchUp();
  testDeterministicReplay();
  puts("graph/physics tests passed");
  return 0;
}
