#include "EventEngine.h"
#include "OperationalLayout.h"
#include <math.h>

namespace {
static_assert(visual_config::kOperationalLiveEntityCapacity <=
              visual_config::kOperationalNodeCapacity,
              "Operational graph reserve must hold every active EventEngine entity");
static_assert(12U + 16U <= visual_config::kOperationalConnectionCapacity,
              "Operational links must hold all agent and tool relationships");
constexpr float kTau = 6.28318530718f;
const visual_config::RGB kSessionColor = {0, 229, 255};
const visual_config::RGB kAgentColor = {181, 43, 255};
const visual_config::RGB kPromptColor = {181, 43, 255};
const visual_config::RGB kCompleteColor = {255, 255, 255};
const visual_config::RGB kErrorColor = {255, 38, 72};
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
                               visual_config::RGB color, float energy, uint8_t palette,
                               NodeRole role, float nodeRadius) {
  const StarNode* p = parent == kNoNodeId ? nullptr : scene_.graph().findNode(parent);
  if (parent != kNoNodeId && (!p || p->layer != NodeLayer::OPERATIONAL)) return kNoNodeId;
  // Hash-based placement keeps event mapping deterministic without a PRNG or heap.
  uint32_t h = id * 2654435761UL;
  const float angle = (h & 0xFFFFU) * (kTau / 65536.0f);
  const VisualPosition center = p ? p->position : operational_layout::anchor(cluster - 3U);
  VisualPosition position=center;
  if(p || operational_layout::clearance(scene_.graph(),center,operational_layout::glowRadius(role))<0)
    position=operational_layout::place(scene_.graph(),center,role,id);
  const float x=position.x, y=position.y;
  NodeSeed seed = {{x, y}, {0.0f, 0.0f}, nodeRadius, color, energy, angle, energy,
                   palette, cluster, parent, role, NodeLayer::OPERATIONAL};
  const NodeId node = scene_.graph().addNode(seed, false);
  if (node == kNoNodeId) return node;
  if (parent != kNoNodeId) {
    const ConnectionId connection = scene_.graph().addConnection(
        parent, node, 0.85f, angle, 0.0f);
    if (connection == kNoConnectionId) {
      scene_.graph().beginRemoveNode(node, 0.0f);
      return kNoNodeId;
    }
    scene_.emitOperationalParticle(connection, color);
  }
  stats_.lastAssignedColor = color;
  scene_.triggerSemanticEffect(node, color, visual_config::kEventPulseIntensity,
                               visual_config::kEventEffectDurationSeconds);
  return node;
}

void EventEngine::pulse(NodeId id, float energy, visual_config::RGB color) {
  StarNode* node = scene_.graph().findNode(id);
  if (!node || node->removing) return;
  node->energy = energy > 1.0f ? 1.0f : energy;
  (void)color; // Semantic colors live in transient effects; preserve entity hue.
}

visual_config::RGB EventEngine::toolColor(ToolCategory category) const {
  switch (category) {
    case ToolCategory::READ: return {0, 123, 255};
    case ToolCategory::WRITE: return {255, 173, 50};
    case ToolCategory::EDIT: return {255, 173, 50};
    case ToolCategory::SHELL: return {255, 220, 40};
    case ToolCategory::SEARCH: return {0, 229, 255};
    default: return {216, 112, 255};
  }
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
    uint8_t slot=0;
    for(;slot<kSessions;++slot) {
      bool occupied=false;
      for(const auto& session:sessions_) {
        const StarNode* root=session.active ? scene_.graph().findNode(session.node) : nullptr;
        if(root && root->clusterId==3U+slot) occupied=true;
      }
      if(!occupied) break;
    }
    const uint8_t cluster = static_cast<uint8_t>(3U + slot);
    const NodeId n = createNode(e.sessionId, kNoNodeId, cluster, kSessionColor,
                                1.0f, 1, NodeRole::SESSION,
                                visual_config::kSessionCoreRadius);
    ok = n && allocate(sessions_, kSessions, e.sessionId, 0, n);
  } else if (e.kind == EventKind::PROMPT_RECEIVED) {
    const Entity* s = find(sessions_, kSessions, e.sessionId);
    const Entity* a = find(agents_, kAgents, e.agentId);
    if (!s || !a || a->owner != e.sessionId || e.toolId || e.parentAgentId) {
      ++stats_.missingReferences; return false;
    }
    pulse(a->node, visual_config::kEventPulseIntensity, kPromptColor);
    scene_.triggerSemanticEffect(a->node, kPromptColor, visual_config::kEventPulseIntensity,
                                 visual_config::kEventEffectDurationSeconds);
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
                                         parentAgent ? visual_config::RGB{255, 40, 230} : kAgentColor, 0.92f, 0, parentAgent ? NodeRole::SECONDARY : NodeRole::PRIMARY,
                                         visual_config::kAgentCoreRadius) : 0;
    // Keep parent-child edges in the graph even for nested agent runs.
    if (n && parentAgent) scene_.graph().setParent(n, parentAgent->node);
    ok = n && allocate(agents_, kAgents, e.agentId, e.sessionId, n);
  } else if (e.kind == EventKind::TOOL_STARTED) {
    const Entity* a = find(agents_, kAgents, e.agentId);
    if (!a || !e.toolId || a->owner != e.sessionId) { ++stats_.missingReferences; return false; }
    if (find(tools_, kTools, e.toolId)) { ++stats_.invalidEvents; return false; }
    if (toolCount() >= kTools) { ++stats_.capacityDrops; return false; }
    const StarNode* parent = scene_.graph().findNode(a->node);
    const visual_config::RGB color = toolColor(e.toolCategory);
    const NodeId n = parent ? createNode(e.toolId, a->node, parent->clusterId,
                                         color, 1.0f, 2, NodeRole::TOOL,
                                         visual_config::kToolCoreRadius) : 0;
    ok = n && allocate(tools_, kTools, e.toolId, e.agentId, n);
    if (ok) pulse(a->node, 0.86f, kAgentColor);
  } else if (e.kind == EventKind::TOOL_COMPLETED || e.kind == EventKind::TOOL_FAILED) {
    Entity* t = find(tools_, kTools, e.toolId);
    if (!t || t->owner != e.agentId) { ++stats_.missingReferences; return false; }
    Entity* a = find(agents_, kAgents, e.agentId);
    const visual_config::RGB effectColor = e.kind == EventKind::TOOL_FAILED
                                               ? kErrorColor : kCompleteColor;
    pulse(t->node, e.kind == EventKind::TOOL_FAILED ? 1.0f : 0.72f, effectColor);
    if (a) pulse(a->node, e.kind == EventKind::TOOL_FAILED ? 0.92f : 0.66f,
                 effectColor);
    scene_.triggerSemanticEffect(t->node, effectColor, visual_config::kEventPulseIntensity,
        e.kind == EventKind::TOOL_FAILED ? visual_config::kErrorEffectDurationSeconds
                                         : visual_config::kCompletionPulseSeconds);
    scene_.graph().completeNode(t->node, visual_config::kToolFadeDurationSeconds);
    t->active = false; ok = true;
  } else if (e.kind == EventKind::AGENT_COMPLETED || e.kind == EventKind::AGENT_FAILED) {
    Entity* a = find(agents_, kAgents, e.agentId);
    if (!a || a->owner != e.sessionId) { ++stats_.missingReferences; return false; }
    const visual_config::RGB effectColor = e.kind == EventKind::AGENT_FAILED
                                               ? kErrorColor : kCompleteColor;
    pulse(a->node, e.kind == EventKind::AGENT_FAILED ? 1.0f : 0.72f, effectColor);
    for (uint8_t i = 0; i < kTools; ++i) {
      if (tools_[i].active && tools_[i].owner == e.agentId) {
        scene_.graph().completeNode(tools_[i].node, visual_config::kToolFadeDurationSeconds);
        tools_[i].active = false;
      }
    }
    scene_.triggerSemanticEffect(a->node, effectColor, visual_config::kEventPulseIntensity,
        e.kind == EventKind::AGENT_FAILED ? visual_config::kErrorEffectDurationSeconds
                                          : visual_config::kCompletionPulseSeconds);
    scene_.graph().completeNode(a->node, visual_config::kAgentFadeDurationSeconds);
    a->active = false; ok = true;
  } else { // session completion
    Entity* s = find(sessions_, kSessions, e.sessionId);
    if (!s || e.agentId || e.toolId || e.parentAgentId) { ++stats_.missingReferences; return false; }
    pulse(s->node, 0.52f, kCompleteColor);
    for (uint8_t i = 0; i < kAgents; ++i) {
      if (agents_[i].active && agents_[i].owner == e.sessionId) {
        for (uint8_t j = 0; j < kTools; ++j) {
          if (tools_[j].active && tools_[j].owner == agents_[i].id) {
            scene_.graph().completeNode(tools_[j].node, visual_config::kToolFadeDurationSeconds);
            tools_[j].active = false;
          }
        }
        scene_.graph().completeNode(agents_[i].node, visual_config::kAgentFadeDurationSeconds);
        agents_[i].active = false;
      }
    }
    scene_.triggerSemanticEffect(s->node, kCompleteColor, visual_config::kEventPulseIntensity,
                                 visual_config::kCompletionPulseSeconds);
    scene_.graph().completeNode(s->node, visual_config::kSessionFadeDurationSeconds);
    s->active = false; ok = true;
  }
  if (!ok) ++stats_.capacityDrops;
  else {
    remember(e.eventId); ++stats_.accepted; ++stats_.acceptedByType[static_cast<uint8_t>(e.kind)];
    stats_.lastAccepted = e.kind;
    if (acceptedCallback_) acceptedCallback_(callbackContext_, e);
  }
  return ok;
}

uint8_t EventEngine::sessionCount() const { uint8_t n=0; for (uint8_t i=0;i<kSessions;++i) n += sessions_[i].active; return n; }
uint8_t EventEngine::agentCount() const { uint8_t n=0; for (uint8_t i=0;i<kAgents;++i) n += agents_[i].active; return n; }
uint8_t EventEngine::toolCount() const { uint8_t n=0; for (uint8_t i=0;i<kTools;++i) n += tools_[i].active; return n; }
