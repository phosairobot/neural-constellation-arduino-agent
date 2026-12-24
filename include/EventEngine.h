#pragma once

#include "ConstellationEngine.h"
#include <stdint.h>

// Normalized firmware vocabulary. IDs are internal opaque identifiers; no
// provider names, payload text, paths, prompts, or serialized data are stored.
enum class EventKind : uint8_t {
  SESSION_STARTED, PROMPT_RECEIVED, AGENT_STARTED, TOOL_STARTED, TOOL_COMPLETED, TOOL_FAILED,
  AGENT_COMPLETED, AGENT_FAILED, SESSION_COMPLETED
};

enum class ToolCategory : uint8_t { OTHER, READ, WRITE, EDIT, SHELL, SEARCH };

struct NormalizedEvent {
  uint32_t eventId;   // nonzero idempotency key
  EventKind kind;
  uint32_t sessionId; // internal correlation IDs; 0 when not applicable
  uint32_t agentId;
  uint32_t toolId;
  uint32_t parentAgentId;
  ToolCategory toolCategory;
};

struct EventEngineStats {
  uint32_t acceptedByType[9];
  EventKind lastAccepted;
  visual_config::RGB lastAssignedColor;
  uint32_t accepted, duplicates, missingReferences, invalidEvents, capacityDrops;
};

class EventEngine {
public:
  using AcceptedEventCallback = void (*)(void*, const NormalizedEvent&);
  explicit EventEngine(ConstellationEngine& scene);
  void setAcceptedEventCallback(AcceptedEventCallback callback, void* context) {
    acceptedCallback_ = callback; callbackContext_ = context;
  }
  void reset();
  bool process(const NormalizedEvent& event);
  const EventEngineStats& stats() const { return stats_; }
  uint8_t sessionCount() const;
  uint8_t agentCount() const;
  uint8_t toolCount() const;

private:
  struct Entity { uint32_t id; NodeId node; uint32_t owner; bool active; };
  static const uint8_t kSessions = 4, kAgents = 12, kTools = 16, kRecentEvents = 32;
  Entity sessions_[kSessions]{};
  Entity agents_[kAgents]{};
  Entity tools_[kTools]{};
  uint32_t recent_[kRecentEvents]{};
  uint8_t recentCursor_ = 0;
  EventEngineStats stats_{};
  ConstellationEngine& scene_;
  AcceptedEventCallback acceptedCallback_ = nullptr;
  void* callbackContext_ = nullptr;

  Entity* find(Entity* entities, uint8_t capacity, uint32_t id);
  const Entity* find(const Entity* entities, uint8_t capacity, uint32_t id) const;
  Entity* allocate(Entity* entities, uint8_t capacity, uint32_t id, uint32_t owner,
                   NodeId node);
  NodeId createNode(uint32_t id, NodeId parent, uint8_t cluster,
                    visual_config::RGB color, float energy, uint8_t palette,
                    NodeRole role, float nodeRadius);
  void pulse(NodeId node, float energy, visual_config::RGB color);
  visual_config::RGB toolColor(ToolCategory category) const;
  bool isDuplicate(uint32_t eventId) const;
  bool remember(uint32_t eventId);
};
