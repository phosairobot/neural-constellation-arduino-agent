#include "SerialProtocol.h"
#include <ArduinoJson.h>
#include <string.h>

namespace {
const char* const kRejectionReasons[] = {
  "malformed_json", "unknown_field", "invalid_version_type", "unsupported_version",
  "invalid_metadata", "invalid_or_missing_field", "unknown_event_type", "invalid_identifier",
  "invalid_event_fields", "unknown_tool_type", "missing_session", "missing_agent",
  "missing_parent", "missing_tool", "session_capacity", "agent_capacity", "tool_capacity",
  "event_engine_rejected", "oversized", "invalid_event"
};
static_assert(sizeof(kRejectionReasons)/sizeof(kRejectionReasons[0]) == SerialProtocolStats::kRejectionReasonCount,
              "Every fixed rejection reason must have a counter");
enum class ParseResult : uint8_t { OK, INVALID, VERSION };

bool validChars(const char* value, size_t length, bool provider) {
  if (!value || !length) return false;
  for (size_t i = 0; i < length; ++i) {
    const char c = value[i];
    const bool alpha = (c >= 'a' && c <= 'z') || (!provider && c >= 'A' && c <= 'Z');
    const bool digit = c >= '0' && c <= '9';
    if (!(alpha || digit || c == '.' || c == '_' || c == '-' || (!provider && c == ':'))) return false;
  }
  return true;
}

bool readText(JsonVariantConst value, char* output, size_t capacity,
              size_t maximum, bool provider, bool required = true) {
  if (value.isNull()) return !required;
  if (!value.is<const char*>()) return false;
  const JsonString text = value.as<JsonString>();
  const size_t length = text.size();
  if (length > maximum || length >= capacity || !validChars(text.c_str(), length, provider)) return false;
  memcpy(output, text.c_str(), length);
  output[length] = '\0';
  return true;
}

bool allowedKey(const char* key) {
  static const char* keys[] = {"v", "seq", "event_id", "agent", "session", "agent_id",
                                "parent_id", "event", "tool", "tool_id", "timestamp"};
  for (uint8_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i)
    if (strcmp(key, keys[i]) == 0) return true;
  return false;
}

bool parseKind(const char* text, EventKind& kind) {
  if (strcmp(text, "session_start") == 0) kind = EventKind::SESSION_STARTED;
  else if (strcmp(text, "prompt_received") == 0) kind = EventKind::PROMPT_RECEIVED;
  else if (strcmp(text, "agent_start") == 0) kind = EventKind::AGENT_STARTED;
  else if (strcmp(text, "agent_complete") == 0) kind = EventKind::AGENT_COMPLETED;
  else if (strcmp(text, "agent_error") == 0) kind = EventKind::AGENT_FAILED;
  else if (strcmp(text, "tool_start") == 0) kind = EventKind::TOOL_STARTED;
  else if (strcmp(text, "tool_complete") == 0) kind = EventKind::TOOL_COMPLETED;
  else if (strcmp(text, "tool_error") == 0) kind = EventKind::TOOL_FAILED;
  else if (strcmp(text, "session_complete") == 0) kind = EventKind::SESSION_COMPLETED;
  else return false;
  return true;
}

bool parseTool(const char* text, ToolCategory& category) {
  if (strcmp(text, "read") == 0) category = ToolCategory::READ;
  else if (strcmp(text, "write") == 0) category = ToolCategory::WRITE;
  else if (strcmp(text, "edit") == 0) category = ToolCategory::EDIT;
  else if (strcmp(text, "shell") == 0) category = ToolCategory::SHELL;
  else if (strcmp(text, "search") == 0) category = ToolCategory::SEARCH;
  else if (strcmp(text, "other") == 0) category = ToolCategory::OTHER;
  else return false;
  return true;
}
}

SerialProtocol::SerialProtocol(EventEngine& events) : events_(events) {}

const char* SerialProtocol::rejectionReasonName(uint8_t index) {
  return index < SerialProtocolStats::kRejectionReasonCount ? kRejectionReasons[index] : "unknown";
}

void SerialProtocol::reject(const char* reason) {
  for (uint8_t i=0;i<SerialProtocolStats::kRejectionReasonCount;++i)
    if (!strcmp(reason,kRejectionReasons[i])) { ++stats_.rejectedByReason[i]; break; }
  if (!strncmp(reason, "missing_", 8)) ++stats_.identityMissing;
  if (!strcmp(reason, "session_capacity") || !strcmp(reason, "agent_capacity") ||
      !strcmp(reason, "tool_capacity")) ++stats_.identityCapacity;
  size_t i = 0;
  while (reason[i] && i + 1 < sizeof(lastRejectionReason_)) {
    lastRejectionReason_[i] = reason[i]; ++i;
  }
  lastRejectionReason_[i] = '\0';
}

void SerialProtocol::reset() {
  lineLength_ = 0; discardUntilNewline_ = false; pendingCr_ = false;
  eventCursor_ = 0; nextInternalId_ = 1; stats_ = SerialProtocolStats{};
  strcpy(lastEventType_, "none"); strcpy(lastRejectionReason_, "none");
  memset(line_, 0, sizeof(line_));
  memset(sessions_, 0, sizeof(sessions_)); memset(agents_, 0, sizeof(agents_));
  memset(tools_, 0, sizeof(tools_)); memset(eventIds_, 0, sizeof(eventIds_));
}

uint32_t SerialProtocol::allocateInternalId() {
  uint32_t result = nextInternalId_++;
  if (!result) result = nextInternalId_++;
  return result;
}

void SerialProtocol::feedByte(uint8_t byte) {
  ++stats_.receivedBytes;
  if (byte == '\n') {
    ++stats_.receivedLines;
    if (discardUntilNewline_) {
      discardUntilNewline_ = false; lineLength_ = 0; pendingCr_ = false;
      return;
    }
    if (!pendingCr_ && lineLength_ == 0) return;
    if (pendingCr_) pendingCr_ = false;
    line_[lineLength_] = '\0';
    if (!parseLine()) ++stats_.droppedEvents;
    lineLength_ = 0;
    return;
  }
  if (discardUntilNewline_) return;
  if (pendingCr_) {
    pendingCr_ = false;
    if (lineLength_ >= kMaximumLineBytes) {
      discardUntilNewline_ = true; ++stats_.oversizedMessages; ++stats_.droppedEvents; reject("oversized"); return;
    }
    line_[lineLength_++] = '\r';
  }
  if (byte == '\r') { pendingCr_ = true; return; }
  if (lineLength_ >= kMaximumLineBytes) {
    discardUntilNewline_ = true; ++stats_.oversizedMessages; ++stats_.droppedEvents; reject("oversized"); return;
  }
  line_[lineLength_++] = static_cast<char>(byte);
}

bool SerialProtocol::parseLine() {
  if (lineLength_ == 0) return true;
  strcpy(lastRejectionReason_, "none");
  strcpy(lastEventType_, "invalid");
  StaticJsonDocument<768> document;
  const DeserializationError error = deserializeJson(document, line_);
  if (error || !document.is<JsonObject>()) { ++stats_.invalidEvents; reject("malformed_json"); return false; }
  const JsonObjectConst object = document.as<JsonObjectConst>();
  for (JsonPairConst pair : object) {
    if (!allowedKey(pair.key().c_str())) { ++stats_.invalidEvents; reject("unknown_field"); return false; }
  }
  const JsonVariantConst version = object["v"];
  if (!version.is<uint32_t>()) { ++stats_.invalidEvents; reject("invalid_version_type"); return false; }
  if (version.as<uint32_t>() != 1) { ++stats_.unsupportedVersions; reject("unsupported_version"); return false; }
  if (!processObject(object)) { ++stats_.invalidEvents; if (!strcmp(lastRejectionReason_, "none")) reject("invalid_event"); return false; }
  return true;
}

SerialProtocol::SessionIdentity* SerialProtocol::findSession(const char* provider, const char* external) {
  for (uint8_t i = 0; i < kSessionSlots; ++i)
    if (sessions_[i].active && strcmp(sessions_[i].provider, provider) == 0 &&
        strcmp(sessions_[i].external, external) == 0) return &sessions_[i];
  return nullptr;
}

SerialProtocol::AgentIdentity* SerialProtocol::findAgent(uint32_t session, const char* external) {
  for (uint8_t i = 0; i < kAgentSlots; ++i)
    if (agents_[i].active && agents_[i].session == session &&
        strcmp(agents_[i].external, external) == 0) return &agents_[i];
  return nullptr;
}

SerialProtocol::ToolIdentity* SerialProtocol::findTool(uint32_t session, uint32_t agent,
                                                        const char* external) {
  for (uint8_t i = 0; i < kToolSlots; ++i)
    if (tools_[i].active && tools_[i].session == session && tools_[i].agent == agent &&
        strcmp(tools_[i].external, external) == 0) return &tools_[i];
  return nullptr;
}

SerialProtocol::EventIdentity* SerialProtocol::findEventId(const char* provider, const char* external) {
  for (uint8_t i = 0; i < kEventSlots; ++i)
    if (eventIds_[i].active && strcmp(eventIds_[i].provider, provider) == 0 &&
        strcmp(eventIds_[i].external, external) == 0) return &eventIds_[i];
  return nullptr;
}

void SerialProtocol::removeAgent(uint32_t session, uint32_t agent) {
  for (uint8_t i = 0; i < kToolSlots; ++i)
    if (tools_[i].active && tools_[i].session == session && tools_[i].agent == agent)
      tools_[i].active = false;
  for (uint8_t i = 0; i < kAgentSlots; ++i)
    if (agents_[i].active && agents_[i].session == session && agents_[i].internal == agent)
      agents_[i].active = false;
}

void SerialProtocol::removeSession(uint32_t session) {
  for (uint8_t i = 0; i < kAgentSlots; ++i)
    if (agents_[i].active && agents_[i].session == session) removeAgent(session, agents_[i].internal);
  for (uint8_t i = 0; i < kSessionSlots; ++i)
    if (sessions_[i].active && sessions_[i].internal == session) sessions_[i].active = false;
}

bool SerialProtocol::processObject(JsonObjectConst document) {
  const uint32_t sequence = document["seq"].as<uint32_t>();
  const uint64_t timestamp = document["timestamp"].as<uint64_t>();
  if (!document["seq"].is<uint32_t>() || !sequence || !document["timestamp"].is<uint64_t>()) { reject("invalid_metadata"); return false; }
  (void)sequence; (void)timestamp; // Advisory metadata; never ordering or identity.

  char provider[25]{}, sessionText[33]{}, eventText[33]{}, eventName[24]{};
  char agentText[33]{}, parentText[33]{}, toolText[25]{}, toolIdText[33]{};
  if (!readText(document["agent"], provider, sizeof(provider), 24, true) ||
      !readText(document["session"], sessionText, sizeof(sessionText), 32, false) ||
      !readText(document["event_id"], eventText, sizeof(eventText), 32, false) ||
      !readText(document["event"], eventName, sizeof(eventName), 23, true)) { reject("invalid_or_missing_field"); return false; }
  EventKind kind;
  if (!parseKind(eventName, kind)) { reject("unknown_event_type"); return false; }
  strcpy(lastEventType_, eventName); // Only a recognized vocabulary value reaches diagnostics.
  const bool hasAgent = !document["agent_id"].isNull();
  const bool hasParent = !document["parent_id"].isNull();
  const bool hasTool = !document["tool"].isNull();
  const bool hasToolId = !document["tool_id"].isNull();
  if ((hasAgent && !readText(document["agent_id"], agentText, sizeof(agentText), 32, false)) ||
      (hasParent && !readText(document["parent_id"], parentText, sizeof(parentText), 32, false)) ||
      (hasToolId && !readText(document["tool_id"], toolIdText, sizeof(toolIdText), 32, false)) ||
      (hasTool && !readText(document["tool"], toolText, sizeof(toolText), 24, true))) { reject("invalid_identifier"); return false; }

  const bool toolEvent = kind == EventKind::TOOL_STARTED || kind == EventKind::TOOL_COMPLETED ||
                         kind == EventKind::TOOL_FAILED;
  const bool sessionEvent = kind == EventKind::SESSION_STARTED || kind == EventKind::SESSION_COMPLETED;
  if (sessionEvent && (hasAgent || hasParent || hasTool || hasToolId)) { reject("invalid_event_fields"); return false; }
  if (!sessionEvent && !hasAgent) { reject("missing_agent"); return false; }
  if (toolEvent != hasToolId || (hasTool && !toolEvent) ||
      (hasParent && kind != EventKind::AGENT_STARTED)) { reject("invalid_event_fields"); return false; }

  ToolCategory category = ToolCategory::OTHER;
  if (hasTool && !parseTool(toolText, category)) { reject("unknown_tool_type"); return false; }
  ++stats_.parserAccepted;

  SessionIdentity* session = findSession(provider, sessionText);
  bool newSession = false, newAgent = false, newTool = false;
  if (kind == EventKind::SESSION_STARTED) {
    if (!session) {
      for (uint8_t i = 0; i < kSessionSlots; ++i) if (!sessions_[i].active) {
        session = &sessions_[i]; strcpy(session->provider, provider); strcpy(session->external, sessionText);
        session->internal = allocateInternalId(); session->active = true; newSession = true; break;
      }
    }
    if (!session) { reject("session_capacity"); return false; }
  } else if (!session) { reject("missing_session"); return false; }

  NormalizedEvent event{};
  event.kind = kind; event.sessionId = session->internal; event.toolCategory = category;
  AgentIdentity* agent = nullptr;
  ToolIdentity* tool = nullptr;
  if (hasAgent) {
    agent = findAgent(session->internal, agentText);
    if (kind == EventKind::AGENT_STARTED && !agent) {
      for (uint8_t i = 0; i < kAgentSlots; ++i) if (!agents_[i].active) {
        agent = &agents_[i]; strcpy(agent->external, agentText); agent->session = session->internal;
        agent->internal = allocateInternalId(); agent->active = true; newAgent = true; break;
      }
    }
    if (!agent) { if (newSession) session->active = false; reject(kind == EventKind::AGENT_STARTED ? "agent_capacity" : "missing_agent"); return false; }
    event.agentId = agent->internal;
  }
  if (hasParent) {
    AgentIdentity* parent = findAgent(session->internal, parentText);
    if (!parent || parent == agent) { if (newAgent) agent->active = false; if (newSession) session->active = false; reject("missing_parent"); return false; }
    event.parentAgentId = parent->internal;
  }
  if (toolEvent) {
    tool = findTool(session->internal, agent->internal, toolIdText);
    if (kind == EventKind::TOOL_STARTED && !tool) {
      for (uint8_t i = 0; i < kToolSlots; ++i) if (!tools_[i].active) {
        tool = &tools_[i]; strcpy(tool->external, toolIdText); tool->session = session->internal;
        tool->agent = agent->internal; tool->internal = allocateInternalId(); tool->active = true;
        newTool = true; break;
      }
    }
    if (!tool) { if (newAgent) agent->active = false; reject(kind == EventKind::TOOL_STARTED ? "tool_capacity" : "missing_tool"); return false; }
    event.toolId = tool->internal;
  }
  EventIdentity* previousEvent = findEventId(provider, eventText);
  if (previousEvent) event.eventId = previousEvent->internal;
  else event.eventId = allocateInternalId();
  if (!events_.process(event)) {
    ++stats_.eventEngineRejected;
    reject("event_engine_rejected");
    if (newTool) tool->active = false;
    if (newAgent) agent->active = false;
    if (newSession) session->active = false;
    return false;
  }
  ++stats_.validEvents;
  if (!previousEvent) {
    EventIdentity& slot = eventIds_[eventCursor_];
    strcpy(slot.provider, provider); strcpy(slot.external, eventText); slot.internal = event.eventId;
    slot.active = true; eventCursor_ = static_cast<uint8_t>((eventCursor_ + 1U) % kEventSlots);
  }
  if (kind == EventKind::TOOL_COMPLETED || kind == EventKind::TOOL_FAILED) tool->active = false;
  if (kind == EventKind::AGENT_COMPLETED || kind == EventKind::AGENT_FAILED) removeAgent(session->internal, agent->internal);
  if (kind == EventKind::SESSION_COMPLETED) removeSession(session->internal);
  return true;
}
