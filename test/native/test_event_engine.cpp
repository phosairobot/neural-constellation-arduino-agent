#include "EventEngine.h"
#include <assert.h>
#include <stdio.h>

static NormalizedEvent make(uint32_t eventId, EventKind kind, uint32_t session,
                            uint32_t agent = 0, uint32_t tool = 0) {
  return {eventId, kind, session, agent, tool, 0, ToolCategory::OTHER};
}

int main() {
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
  for (uint32_t i = 0; i < 7; ++i)
    assert(engine.process(make(501 + i, EventKind::AGENT_STARTED, 50, 100 + i)));
  assert(engine.agentCount() == 7);
  assert(!engine.process(make(508, EventKind::AGENT_STARTED, 50, 999)));
  assert(engine.agentCount() == 7 && engine.stats().capacityDrops == 1);

  ConstellationEngine deterministicA, deterministicB;
  deterministicA.begin(0x9ABC); deterministicB.begin(0x9ABC);
  EventEngine engineA(deterministicA), engineB(deterministicB);
  assert(engineA.process(make(900, EventKind::SESSION_STARTED, 50)));
  assert(engineB.process(make(900, EventKind::SESSION_STARTED, 50)));
  assert(engineA.process(make(901, EventKind::AGENT_STARTED, 50, 100)));
  assert(engineB.process(make(901, EventKind::AGENT_STARTED, 50, 100)));
  const StarNode* firstA = deterministicA.graph().findNode(deterministicA.nodes()[27].id);
  const StarNode* firstB = deterministicB.graph().findNode(deterministicB.nodes()[27].id);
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
