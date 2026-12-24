#pragma once

#include "EventEngine.h"
#include <ArduinoJson.h>
#include <stdint.h>

struct SerialProtocolStats {
  static const uint8_t kRejectionReasonCount = 20;
  uint32_t rejectedByReason[kRejectionReasonCount]{};
  uint32_t receivedBytes = 0;
  uint32_t receivedLines = 0;
  uint32_t validEvents = 0;
  uint32_t invalidEvents = 0;
  uint32_t oversizedMessages = 0;
  uint32_t unsupportedVersions = 0;
  uint32_t eventEngineRejected = 0;
  uint32_t droppedEvents = 0;
  uint32_t parserAccepted = 0; // Valid schema, before identity/EventEngine checks.
  uint32_t identityMissing = 0, identityCapacity = 0;
};

class SerialProtocol {
public:
  static const uint16_t kMaximumLineBytes = 384;
  static const uint8_t kMaximumBytesPerLoop = 64;
  explicit SerialProtocol(EventEngine& events);
  void reset();
  void feedByte(uint8_t byte);
  const SerialProtocolStats& stats() const { return stats_; }
  const char* lastEventType() const { return lastEventType_; }
  const char* lastRejectionReason() const { return lastRejectionReason_; }
  static const char* rejectionReasonName(uint8_t index);

private:
  struct SessionIdentity { char provider[25]; char external[33]; uint32_t internal; bool active; };
  struct AgentIdentity { char external[33]; uint32_t session; uint32_t internal; bool active; };
  struct ToolIdentity { char external[33]; uint32_t session; uint32_t agent; uint32_t internal; bool active; };
  struct EventIdentity { char provider[25]; char external[33]; uint32_t internal; bool active; };
  static const uint8_t kSessionSlots = 4, kAgentSlots = 12, kToolSlots = 16, kEventSlots = 32;

  EventEngine& events_;
  char line_[kMaximumLineBytes + 1]{};
  uint16_t lineLength_ = 0;
  bool discardUntilNewline_ = false;
  bool pendingCr_ = false;
  SessionIdentity sessions_[kSessionSlots]{};
  AgentIdentity agents_[kAgentSlots]{};
  ToolIdentity tools_[kToolSlots]{};
  EventIdentity eventIds_[kEventSlots]{};
  uint8_t eventCursor_ = 0;
  uint32_t nextInternalId_ = 1;
  SerialProtocolStats stats_{};
  char lastEventType_[24] = "none";
  char lastRejectionReason_[32] = "none";

  uint32_t allocateInternalId();
  bool parseLine();
  bool processObject(JsonObjectConst object);
  void reject(const char* reason);
  SessionIdentity* findSession(const char* provider, const char* external);
  AgentIdentity* findAgent(uint32_t session, const char* external);
  ToolIdentity* findTool(uint32_t session, uint32_t agent, const char* external);
  EventIdentity* findEventId(const char* provider, const char* external);
  void removeSession(uint32_t session);
  void removeAgent(uint32_t session, uint32_t agent);
};
