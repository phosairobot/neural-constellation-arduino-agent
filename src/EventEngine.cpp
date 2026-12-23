#include "EventEngine.h"
#include <math.h>

namespace {
constexpr float kTau = 6.28318530718f;
const visual_config::RGB kSessionColor = {0, 229, 255};
const visual_config::RGB kAgentColor = {0, 123, 255};
const visual_config::RGB kToolColor = {181, 43, 255};
const visual_config::RGB kCompleteColor = {70, 235, 190};
const visual_config::RGB kErrorColor = {255, 173, 50};
}

EventEngine::EventEngine(ConstellationEngine& scene) : scene_(scene) {}

void EventEngine::reset() {
  for (uint8_t i = 0; i < kSessions; ++i) sessions_[i] = Entity{};
  for (uint8_t i = 0; i < kAgents; ++i) agents_[i] = Entity{};
  for (uint8_t i = 0; i < kTools; ++i) tools_[i] = Entity{};
  for (uint8_t i = 0; i < kRecentEvents; ++i) recent_[i] = 0;
  recentCursor_ = 0;
  stats_ = EventEngineStats{};
}

EventEngine::Entity* EventEngine::find(Entity* entities, uint8_t capacity, uint32_t id) {
  if (!id) return nullptr;
  for (uint8_t i = 0; i < capacity; ++i)
    if (entities[i].active && entities[i].id == id) return &entities[i];
  return nullptr;
}

const EventEngine::Entity* EventEngine::find(const Entity* entities, uint8_t capacity,
                                              uint32_t id) const {
  if (!id) return nullptr;
  for (uint8_t i = 0; i < capacity; ++i)
    if (entities[i].active && entities[i].id == id) return &entities[i];
  return nullptr;
}

EventEngine::Entity* EventEngine::allocate(Entity* entities, uint8_t capacity,
                                            uint32_t id, uint32_t owner, NodeId node) {
  if (!id || find(entities, capacity, id)) return nullptr;
  for (uint8_t i = 0; i < capacity; ++i) {
    if (!entities[i].active) {
      entities[i] = {id, node, owner, true};
      return &entities[i];
    }
  }
  return nullptr;
}

NodeId EventEngine::createNode(uint32_t id, NodeId parent, uint8_t cluster,
                               visual_config::RGB color, float energy, uint8_t palette) {
  const StarNode* p = scene_.graph().findNode(parent);
  if (!p) return kNoNodeId;
  // Hash-based placement keeps event mapping deterministic without a PRNG or heap.
  uint32_t h = id * 2654435761UL;
  const float angle = (h & 0xFFFFU) * (kTau / 65536.0f);
  const float radius = 11.0f + ((h >> 16) % 8U);
  NodeSeed seed = {{p->position.x + cosf(angle) * radius,
                    p->position.y + sinf(angle) * radius},
                   {0.0f, 0.0f}, 1.0f, color, energy, angle, energy,
                   palette, cluster, parent, NodeRole::SECONDARY};
  const NodeId node = scene_.graph().addNode(seed, false);
  if (node == kNoNodeId) return node;
  if (scene_.graph().addConnection(parent, node, 0.30f, angle, 7.0f) == kNoConnectionId) {
    scene_.graph().beginRemoveNode(node, 0.0f);
    return kNoNodeId;
  }
  return node;
}

void EventEngine::pulse(NodeId id, float energy, visual_config::RGB color) {
  StarNode* node = scene_.graph().findNode(id);
  if (!node || node->removing) return;
  node->energy = energy > 1.0f ? 1.0f : energy;
  node->color = color;
}

bool EventEngine::isDuplicate(uint32_t id) const {
  for (uint8_t i = 0; i < kRecentEvents; ++i) if (recent_[i] == id) return true;
  return false;
}

bool EventEngine::remember(uint32_t id) {
  recent_[recentCursor_] = id;
  recentCursor_ = static_cast<uint8_t>((recentCursor_ + 1U) % kRecentEvents);
  return true;
}

bool EventEngine::process(const NormalizedEvent& e) {
  if (!e.eventId || static_cast<uint8_t>(e.kind) > static_cast<uint8_t>(EventKind::SESSION_COMPLETED) ||
      static_cast<uint8_t>(e.toolCategory) > static_cast<uint8_t>(ToolCategory::SEARCH)) {
    ++stats_.invalidEvents; return false;
  }
  if (isDuplicate(e.eventId)) { ++stats_.duplicates; return false; }
  bool ok = false;
  if (e.kind == EventKind::SESSION_STARTED) {
    if (!e.sessionId || e.agentId || e.toolId || e.parentAgentId) { ++stats_.invalidEvents; return false; }
    if (find(sessions_, kSessions, e.sessionId)) { ++stats_.invalidEvents; return false; }
    if (sessionCount() >= kSessions) { ++stats_.capacityDrops; return false; }
    const uint8_t slot = static_cast<uint8_t>(e.sessionId % 3U);
    const StarNode* anchor = scene_.graph().findNode(scene_.graph().nodes()[slot * 5U + 2U].id);
    const NodeId n = anchor ? createNode(e.sessionId, anchor->id, slot, kSessionColor, 0.82f, 1) : 0;
    ok = n && allocate(sessions_, kSessions, e.sessionId, 0, n);
  } else if (e.kind == EventKind::PROMPT_RECEIVED) {
    const Entity* s = find(sessions_, kSessions, e.sessionId);
    const Entity* a = find(agents_, kAgents, e.agentId);
    if (!s || !a || a->owner != e.sessionId || e.toolId || e.parentAgentId) {
      ++stats_.missingReferences; return false;
    }
    pulse(a->node, 0.88f, kSessionColor);
    ok = true;
  } else if (e.kind == EventKind::AGENT_STARTED) {
    const Entity* s = find(sessions_, kSessions, e.sessionId);
    if (!s || !e.agentId || e.toolId) { ++stats_.missingReferences; return false; }
    if (find(agents_, kAgents, e.agentId)) { ++stats_.invalidEvents; return false; }
    if (agentCount() >= kAgents) { ++stats_.capacityDrops; return false; }
    const Entity* parentAgent = e.parentAgentId ? find(agents_, kAgents, e.parentAgentId) : nullptr;
    if (e.parentAgentId && (!parentAgent || parentAgent->owner != e.sessionId)) {
      ++stats_.missingReferences; return false;
    }
    const NodeId parentId = parentAgent ? parentAgent->node : s->node;
    const StarNode* parent = scene_.graph().findNode(parentId);
    const NodeId n = parent ? createNode(e.agentId, parentId, parent->clusterId,
                                         kAgentColor, 0.72f, 0) : 0;
    // Keep parent-child edges in the graph even for nested agent runs.
    if (n && parentAgent) scene_.graph().setParent(n, parentAgent->node);
    ok = n && allocate(agents_, kAgents, e.agentId, e.sessionId, n);
  } else if (e.kind == EventKind::TOOL_STARTED) {
    const Entity* a = find(agents_, kAgents, e.agentId);
    if (!a || !e.toolId || a->owner != e.sessionId) { ++stats_.missingReferences; return false; }
    if (find(tools_, kTools, e.toolId)) { ++stats_.invalidEvents; return false; }
    if (toolCount() >= kTools) { ++stats_.capacityDrops; return false; }
    const StarNode* parent = scene_.graph().findNode(a->node);
    const NodeId n = parent ? createNode(e.toolId, a->node, parent->clusterId,
                                         kToolColor, 0.94f, 2) : 0;
    ok = n && allocate(tools_, kTools, e.toolId, e.agentId, n);
    if (ok) pulse(a->node, 0.86f, kAgentColor);
  } else if (e.kind == EventKind::TOOL_COMPLETED || e.kind == EventKind::TOOL_FAILED) {
    Entity* t = find(tools_, kTools, e.toolId);
    if (!t || t->owner != e.agentId) { ++stats_.missingReferences; return false; }
    Entity* a = find(agents_, kAgents, e.agentId);
    pulse(t->node, e.kind == EventKind::TOOL_FAILED ? 1.0f : 0.62f,
          e.kind == EventKind::TOOL_FAILED ? kErrorColor : kCompleteColor);
    if (a) pulse(a->node, e.kind == EventKind::TOOL_FAILED ? 0.92f : 0.66f,
                 e.kind == EventKind::TOOL_FAILED ? kErrorColor : kCompleteColor);
    scene_.graph().beginRemoveNode(t->node, 1.4f); t->active = false; ok = true;
  } else if (e.kind == EventKind::AGENT_COMPLETED || e.kind == EventKind::AGENT_FAILED) {
    Entity* a = find(agents_, kAgents, e.agentId);
    if (!a || a->owner != e.sessionId) { ++stats_.missingReferences; return false; }
    pulse(a->node, e.kind == EventKind::AGENT_FAILED ? 1.0f : 0.58f,
          e.kind == EventKind::AGENT_FAILED ? kErrorColor : kCompleteColor);
    for (uint8_t i = 0; i < kTools; ++i) {
      if (tools_[i].active && tools_[i].owner == e.agentId) {
        scene_.graph().beginRemoveNode(tools_[i].node, 1.0f);
        tools_[i].active = false;
      }
    }
    scene_.graph().beginRemoveNode(a->node, 2.0f); a->active = false; ok = true;
  } else { // session completion
    Entity* s = find(sessions_, kSessions, e.sessionId);
    if (!s || e.agentId || e.toolId || e.parentAgentId) { ++stats_.missingReferences; return false; }
    pulse(s->node, 0.52f, kCompleteColor);
    for (uint8_t i = 0; i < kAgents; ++i) {
      if (agents_[i].active && agents_[i].owner == e.sessionId) {
        for (uint8_t j = 0; j < kTools; ++j) {
          if (tools_[j].active && tools_[j].owner == agents_[i].id) {
            scene_.graph().beginRemoveNode(tools_[j].node, 1.0f);
            tools_[j].active = false;
          }
        }
        scene_.graph().beginRemoveNode(agents_[i].node, 1.2f);
        agents_[i].active = false;
      }
    }
    scene_.graph().beginRemoveNode(s->node, 2.4f); s->active = false; ok = true;
  }
  if (!ok) ++stats_.capacityDrops;
  else { remember(e.eventId); ++stats_.accepted; }
  return ok;
}

uint8_t EventEngine::sessionCount() const { uint8_t n=0; for (uint8_t i=0;i<kSessions;++i) n += sessions_[i].active; return n; }
uint8_t EventEngine::agentCount() const { uint8_t n=0; for (uint8_t i=0;i<kAgents;++i) n += agents_[i].active; return n; }
uint8_t EventEngine::toolCount() const { uint8_t n=0; for (uint8_t i=0;i<kTools;++i) n += tools_[i].active; return n; }
