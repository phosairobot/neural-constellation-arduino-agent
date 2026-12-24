#include "EventEngine.h"
#include <assert.h>
#include <stdio.h>

static NormalizedEvent make(uint32_t eventId, EventKind kind, uint32_t session,
                            uint32_t agent = 0, uint32_t tool = 0) {
  return {eventId, kind, session, agent, tool, 0, ToolCategory::OTHER};
}

static void testAmbientOperationalIsolationAndFade() {
  ConstellationEngine scene;
  scene.begin(0x55AAU);
  EventEngine engine(scene);
  const uint8_t ambientInitial = scene.activeNodeCount(NodeLayer::AMBIENT);
  assert(ambientInitial == visual_config::kGraphNodes + visual_config::kAmbientStars);
  assert(scene.activeNodeCount(NodeLayer::OPERATIONAL) == 0);

  // Fill ambient's reserved partition. It must not consume any event capacity.
  while (scene.activeNodeCount(NodeLayer::AMBIENT) < visual_config::kAmbientNodeCapacity) {
    const uint8_t n = scene.activeNodeCount(NodeLayer::AMBIENT);
    NodeSeed seed = {{35.0f + n, 205.0f}, {0, 0}, 1.0f, {70, 90, 120}, 0.2f,
                     0, 0.2f, 0, kNoClusterId, kNoNodeId, NodeRole::BACKGROUND,
                     NodeLayer::AMBIENT};
    assert(scene.graph().addNode(seed) != kNoNodeId);
  }
  NodeSeed extraAmbient = {{100, 100}, {0, 0}, 1, {70, 90, 120}, 0.2f,
                           0, 0.2f, 0, kNoClusterId, kNoNodeId, NodeRole::BACKGROUND,
                           NodeLayer::AMBIENT};
  assert(scene.graph().addNode(extraAmbient) == kNoNodeId);

  uint32_t eventId = 100;
  for (uint32_t sid = 1; sid <= 4; ++sid)
    assert(engine.process(make(eventId++, EventKind::SESSION_STARTED, sid)));
  uint32_t agentIds[12]{};
  uint32_t ownerSessions[12]{};
  for (uint32_t i = 0; i < 4; ++i) {
    const uint32_t sid = i + 1;
    agentIds[i] = sid; ownerSessions[i] = sid; // Intentional numeric collision with ambient NodeIds.
    assert(engine.process(make(eventId++, EventKind::AGENT_STARTED, sid, agentIds[i])));
  }
  for (uint32_t i = 4; i < 12; ++i) {
    const uint32_t sid = i % 4 + 1;
    agentIds[i] = i + 1; ownerSessions[i] = sid;
    NormalizedEvent child = make(eventId++, EventKind::AGENT_STARTED, sid, agentIds[i]);
    child.parentAgentId = sid;
    assert(engine.process(child));
  }
  for (uint32_t i = 0; i < 16; ++i) {
    const uint32_t agentIndex = i % 12;
    NormalizedEvent tool = make(eventId++, EventKind::TOOL_STARTED,
                                ownerSessions[agentIndex], agentIds[agentIndex], i + 1);
    tool.toolCategory = static_cast<ToolCategory>(i % 6);
    assert(engine.process(tool));
  }
  assert(engine.sessionCount() == 4 && engine.agentCount() == 12 && engine.toolCount() == 16);
  assert(scene.activeNodeCount(NodeLayer::AMBIENT) == visual_config::kAmbientNodeCapacity);
  assert(scene.activeNodeCount(NodeLayer::OPERATIONAL) == 32);
  assert(scene.activeConnectionCount(NodeLayer::OPERATIONAL) == 28);
  assert(scene.activeParticleCount() > 0);
  assert(scene.activeSemanticEffectCount() > 0);

  const NodeId ambientId = scene.nodes()[0].id;
  const NodeId operationalId = scene.nodes()[visual_config::kAmbientNodeCapacity].id;
  assert(ambientId == 1 && operationalId != ambientId);
  assert(scene.graph().setParent(operationalId, ambientId) == false);
  assert(scene.graph().addConnection(ambientId, operationalId, 0.4f, 0.0f) == kNoConnectionId);

  const uint8_t beforeCapacityDrops = scene.activeNodeCount(NodeLayer::OPERATIONAL);
  assert(!engine.process(make(eventId++, EventKind::SESSION_STARTED, 5)));
  assert(!engine.process(make(eventId++, EventKind::AGENT_STARTED, 1, 99)));
  assert(!engine.process(make(eventId++, EventKind::TOOL_STARTED, 1, 1, 99)));
  assert(scene.activeNodeCount(NodeLayer::OPERATIONAL) == beforeCapacityDrops);

  // Event correlation uses EventEngine entity tables, never an ambient node ID.
  assert(engine.process(make(eventId++, EventKind::PROMPT_RECEIVED, 1, 1)));
  for (uint32_t sid = 1; sid <= 4; ++sid)
    assert(engine.process(make(eventId++, EventKind::SESSION_COMPLETED, sid)));
  assert(scene.activeNodeCount(NodeLayer::OPERATIONAL) == 32); // Fade begins, not immediate deletion.
  for (uint16_t i = 0; i < 100; ++i) scene.update(1.0f / 30.0f);
  assert(scene.activeNodeCount(NodeLayer::OPERATIONAL) == 0);
  assert(scene.activeNodeCount(NodeLayer::AMBIENT) == visual_config::kAmbientNodeCapacity);
  assert(scene.activeSemanticEffectCount() == 0);
}

int main() {
  testAmbientOperationalIsolationAndFade();
  ConstellationEngine scene;
  scene.begin(0x1234U);
  EventEngine engine(scene);
  const uint8_t baseNodes = scene.activeNodeCount();
  assert(engine.process(make(1, EventKind::SESSION_STARTED, 10)));
  const uint8_t withSession = scene.activeNodeCount();
  assert(withSession == baseNodes + 1);
  assert(!engine.process(make(1, EventKind::SESSION_STARTED, 10)));
  assert(engine.stats().duplicates == 1);
  assert(engine.process(make(2, EventKind::AGENT_STARTED, 10, 11)));
  assert(engine.process(make(3, EventKind::TOOL_STARTED, 10, 11, 12)));
  assert(engine.agentCount() == 1 && engine.toolCount() == 1);
  assert(engine.process(make(4, EventKind::TOOL_FAILED, 10, 11, 12)));
  assert(engine.toolCount() == 0);
  assert(engine.process(make(5, EventKind::AGENT_COMPLETED, 10, 11)));
  assert(engine.process(make(6, EventKind::SESSION_COMPLETED, 10)));
  assert(engine.sessionCount() == 0 && engine.agentCount() == 0);
  assert(!engine.process(make(7, EventKind::AGENT_STARTED, 99, 100)));
  assert(engine.stats().missingReferences == 1);
  assert(engine.process(make(8, EventKind::SESSION_STARTED, 99)));
  assert(engine.process(make(7, EventKind::AGENT_STARTED, 99, 100)));
  assert(!engine.process(make(0, EventKind::SESSION_STARTED, 20)));
  assert(!engine.process(make(8, static_cast<EventKind>(255), 20)));
  assert(engine.stats().invalidEvents == 2);

  engine.reset(); scene.begin(0x5678U);
  for (uint32_t i = 1; i <= 4; ++i)
    assert(engine.process(make(100 + i, EventKind::SESSION_STARTED, 1000 + i)));
  const uint8_t cappedNodes = scene.activeNodeCount();
  assert(!engine.process(make(105, EventKind::SESSION_STARTED, 1005)));
  assert(engine.sessionCount() == 4 && engine.stats().capacityDrops == 1);
  assert(scene.activeNodeCount() == cappedNodes); // rejected events allocate no graph node

  engine.reset(); scene.begin(0x9ABC);
  assert(engine.process(make(500, EventKind::SESSION_STARTED, 50)));
  for (uint32_t i = 0; i < 12; ++i)
    assert(engine.process(make(501 + i, EventKind::AGENT_STARTED, 50, 100 + i)));
  assert(engine.agentCount() == 12);
  assert(!engine.process(make(513, EventKind::AGENT_STARTED, 50, 999)));
  assert(engine.agentCount() == 12 && engine.stats().capacityDrops == 1);

  ConstellationEngine deterministicA, deterministicB;
  deterministicA.begin(0x9ABC); deterministicB.begin(0x9ABC);
  EventEngine engineA(deterministicA), engineB(deterministicB);
  assert(engineA.process(make(900, EventKind::SESSION_STARTED, 50)));
  assert(engineB.process(make(900, EventKind::SESSION_STARTED, 50)));
  assert(engineA.process(make(901, EventKind::AGENT_STARTED, 50, 100)));
  assert(engineB.process(make(901, EventKind::AGENT_STARTED, 50, 100)));
  const StarNode* firstA = deterministicA.graph().findNode(
      deterministicA.nodes()[visual_config::kAmbientNodeCapacity].id);
  const StarNode* firstB = deterministicB.graph().findNode(
      deterministicB.nodes()[visual_config::kAmbientNodeCapacity].id);
  assert(firstA && firstB && firstA->position.x == firstB->position.x &&
         firstA->position.y == firstB->position.y && firstA->color.r == firstB->color.r &&
         firstA->color.g == firstB->color.g && firstA->color.b == firstB->color.b);

  engine.reset(); scene.begin(0x1234U);
  // Every accepted deterministic scenario yields the same topology and stats.
  for (uint32_t cycle = 0; cycle < 4; ++cycle) {
    const uint32_t sid = 100 + cycle, aid = 200 + cycle, tid = 300 + cycle;
    const uint32_t base = cycle * 8;
    assert(engine.process(make(base+1, EventKind::SESSION_STARTED, sid)));
    assert(engine.process(make(base+2, EventKind::AGENT_STARTED, sid, aid)));
    assert(engine.process(make(base+3, EventKind::TOOL_STARTED, sid, aid, tid)));
    assert(engine.process(make(base+4, EventKind::TOOL_COMPLETED, sid, aid, tid)));
    assert(engine.process(make(base+5, EventKind::AGENT_COMPLETED, sid, aid)));
    assert(engine.process(make(base+6, EventKind::SESSION_COMPLETED, sid)));
    for (uint8_t i = 0; i < 12; ++i) scene.update(1.0f / 30.0f);
  }
  assert(engine.stats().accepted == 24);
  assert(scene.activeNodeCount() <= visual_config::kMaxNodes);
  puts("EventEngine native tests passed");
}
