#include "SerialProtocol.h"
#include "VisualRenderData.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static_assert(SerialProtocol::kMaximumBytesPerLoop == 64, "main-loop serial budget changed");

static void feed(SerialProtocol& protocol, const char* text) {
  while (*text) protocol.feedByte(static_cast<uint8_t>(*text++));
}

static void testFragmentedAndMultipleLines() {
  ConstellationEngine scene; scene.begin(42);
  EventEngine engine(scene); SerialProtocol protocol(engine);
  const char* first = "{\"v\":1,\"seq\":1,\"event_id\":\"e1\",\"agent\":\"codex\",\"session\":\"s1\",\"event\":\"session_start\",\"timestamp\":1000}";
  for (size_t i = 0; i < strlen(first); ++i) protocol.feedByte(first[i]);
  assert(protocol.stats().validEvents == 0);
  feed(protocol, "\r\n{\"v\":1,\"seq\":2,\"event_id\":\"e2\",\"agent\":\"codex\",\"session\":\"s1\",\"agent_id\":\"root\",\"event\":\"agent_start\",\"timestamp\":1001}\n");
  assert(protocol.stats().validEvents == 2);
  assert(protocol.stats().receivedLines == 2);
  assert(engine.sessionCount() == 1 && engine.agentCount() == 1);
  const uint8_t beforeDuplicate = scene.activeNodeCount();
  feed(protocol, first); feed(protocol, "\n");
  assert(protocol.stats().eventEngineRejected == 1 && protocol.stats().validEvents == 2);
  assert(engine.stats().duplicates == 1);
  assert(protocol.stats().parserAccepted == 3);
  assert(protocol.stats().rejectedByReason[17] == 1);
  assert(scene.activeNodeCount() == beforeDuplicate); // Stable event_id is suppressed, not rendered twice.
  assert(strcmp(protocol.lastRejectionReason(), "event_engine_rejected") == 0);
  feed(protocol, "\n\r\n");
  assert(protocol.stats().receivedLines == 5); // Duplicate plus empty LF and CRLF lines.
}

static void testMinimalFixtureCreatesVisibleGraphEntities() {
  ConstellationEngine scene; scene.begin(49);
  EventEngine engine(scene); SerialProtocol protocol(engine);
  const uint8_t baseNodes = scene.activeNodeCount();
  FILE* fixture = fopen("test/fixtures/m05_minimal_events.jsonl", "r");
  assert(fixture != nullptr);
  char line[SerialProtocol::kMaximumLineBytes + 2];
  uint8_t index = 0;
  while (fgets(line, sizeof(line), fixture)) {
    feed(protocol, line);
    ++index;
    assert(protocol.stats().validEvents == index);
    const uint8_t expectedAdded = index == 1 ? 1 : index == 2 ? 2 : index >= 4 ? 3 : 2;
    assert(scene.activeNodeCount() == baseNodes + expectedAdded);
  }
  fclose(fixture);
  assert(index == 6);
  assert(protocol.stats().validEvents == 6 && engine.stats().accepted == 6);
  assert(scene.activeNodeCount() == baseNodes + 3); // Completion fades remain in the graph.
}

static void testLifecycleCorrelationAndProviders() {
  ConstellationEngine scene; scene.begin(43);
  EventEngine engine(scene); SerialProtocol protocol(engine);
  feed(protocol,
    "{\"v\":1,\"seq\":1,\"event_id\":\"s-a\",\"agent\":\"provider-a\",\"session\":\"same\",\"event\":\"session_start\",\"timestamp\":1}\n"
    "{\"v\":1,\"seq\":1,\"event_id\":\"s-b\",\"agent\":\"provider-b\",\"session\":\"same\",\"event\":\"session_start\",\"timestamp\":1}\n"
    "{\"v\":1,\"seq\":2,\"event_id\":\"a-a\",\"agent\":\"provider-a\",\"session\":\"same\",\"agent_id\":\"root\",\"event\":\"agent_start\",\"timestamp\":2}\n"
    "{\"v\":1,\"seq\":3,\"event_id\":\"p-a\",\"agent\":\"provider-a\",\"session\":\"same\",\"agent_id\":\"root\",\"event\":\"prompt_received\",\"timestamp\":3}\n"
    "{\"v\":1,\"seq\":4,\"event_id\":\"t1\",\"agent\":\"provider-a\",\"session\":\"same\",\"agent_id\":\"root\",\"tool\":\"read\",\"tool_id\":\"tool-a\",\"event\":\"tool_start\",\"timestamp\":4}\n"
    "{\"v\":1,\"seq\":5,\"event_id\":\"t2\",\"agent\":\"provider-a\",\"session\":\"same\",\"agent_id\":\"root\",\"tool\":\"shell\",\"tool_id\":\"tool-b\",\"event\":\"tool_start\",\"timestamp\":5}\n"
    "{\"v\":1,\"seq\":6,\"event_id\":\"t3\",\"agent\":\"provider-a\",\"session\":\"same\",\"agent_id\":\"root\",\"tool\":\"read\",\"tool_id\":\"tool-a\",\"event\":\"tool_complete\",\"timestamp\":6}\n"
    "{\"v\":1,\"seq\":7,\"event_id\":\"t4\",\"agent\":\"provider-a\",\"session\":\"same\",\"agent_id\":\"root\",\"tool\":\"shell\",\"tool_id\":\"tool-b\",\"event\":\"tool_error\",\"timestamp\":7}\n"
    "{\"v\":1,\"seq\":8,\"event_id\":\"a-child\",\"agent\":\"provider-a\",\"session\":\"same\",\"agent_id\":\"child\",\"parent_id\":\"root\",\"event\":\"agent_start\",\"timestamp\":8}\n"
    "{\"v\":1,\"seq\":9,\"event_id\":\"a-done\",\"agent\":\"provider-a\",\"session\":\"same\",\"agent_id\":\"child\",\"event\":\"agent_complete\",\"timestamp\":9}\n"
    "{\"v\":1,\"seq\":10,\"event_id\":\"s-done\",\"agent\":\"provider-a\",\"session\":\"same\",\"event\":\"session_complete\",\"timestamp\":10}\n");
  assert(protocol.stats().validEvents == 11);
  assert(engine.sessionCount() == 1); // provider-b/same remains distinct.
  assert(engine.agentCount() == 0 && engine.toolCount() == 0);
  feed(protocol, "{\"v\":1,\"seq\":1,\"event_id\":\"restart-1\",\"agent\":\"provider-b\",\"session\":\"new-session\",\"event\":\"session_start\",\"timestamp\":1}\n");
  assert(protocol.stats().validEvents == 12); // Collector sequence may restart.
}

static void testValidationAndRecovery() {
  ConstellationEngine scene; scene.begin(44);
  EventEngine engine(scene); SerialProtocol protocol(engine);
  feed(protocol, "{bad json}\n");
  assert(strcmp(protocol.lastRejectionReason(), "malformed_json") == 0);
  feed(protocol, "{\"v\":1,\"seq\":1,\"event_id\":\"e\",\"agent\":\"p\",\"event\":\"session_start\",\"timestamp\":1}\n");
  assert(strcmp(protocol.lastRejectionReason(), "invalid_or_missing_field") == 0);
  feed(protocol, "{\"v\":2,\"seq\":1,\"event_id\":\"e\",\"agent\":\"p\",\"session\":\"s\",\"event\":\"session_start\",\"timestamp\":1}\n");
  feed(protocol, "{\"v\":1,\"seq\":1,\"event_id\":\"e\",\"agent\":\"p\",\"session\":\"s\",\"event\":\"future\",\"timestamp\":1}\n");
  assert(strcmp(protocol.lastRejectionReason(), "unknown_event_type") == 0);
  assert(strcmp(protocol.lastEventType(), "invalid") == 0);
  feed(protocol, "{\"v\":1,\"seq\":1,\"event_id\":\"e\",\"agent\":\"p\",\"session\":\"s\",\"event\":\"session_start\",\"timestamp\":1,\"payload\":\"secret\"}\n");
  feed(protocol, "{\"v\":1,\"seq\":1,\"event_id\":\"e\",\"agent\":\"p\",\"session\":\"s\",\"agent_id\":9,\"event\":\"session_start\",\"timestamp\":1}\n");
  feed(protocol, "{\"v\":1,\"seq\":1,\"event_id\":\"e\",\"agent\":\"p\",\"event\":\"session_start\",\"timestamp\":1}\n");
  char oversized[SerialProtocol::kMaximumLineBytes + 40];
  memset(oversized, 'x', sizeof(oversized)-1); oversized[sizeof(oversized)-1] = '\0';
  feed(protocol, oversized); feed(protocol, "\n");
  feed(protocol, "{\"v\":1,\"seq\":2,\"event_id\":\"e2\",\"agent\":\"p\",\"session\":\"s\",\"event\":\"session_start\",\"timestamp\":2}\n");
  assert(protocol.stats().invalidEvents == 6);
  assert(protocol.stats().unsupportedVersions == 1);
  assert(protocol.stats().oversizedMessages == 1 && protocol.stats().droppedEvents == 8);
  assert(protocol.stats().validEvents == 1 && engine.sessionCount() == 1);
}

static void testMaximumLengthAndIdentifierRejection() {
  ConstellationEngine scene; scene.begin(45);
  EventEngine engine(scene); SerialProtocol protocol(engine);
  char line[SerialProtocol::kMaximumLineBytes + 2];
  const char* prefix = "{\"v\":1,\"seq\":1,\"event_id\":\"e\",\"agent\":\"p\",\"session\":\"ssssssssssssssssssssssssssssssss\",\"event\":\"session_start\",\"timestamp\":1}";
  const size_t length = strlen(prefix);
  memcpy(line, prefix, length);
  memset(line + length, ' ', SerialProtocol::kMaximumLineBytes - length);
  line[SerialProtocol::kMaximumLineBytes] = '\r'; line[SerialProtocol::kMaximumLineBytes+1] = '\0';
  feed(protocol, line); feed(protocol, "\n");
  assert(protocol.stats().validEvents == 1);
  protocol.reset(); engine.reset(); scene.begin(46);
  char tooLong[40]; memset(tooLong, 'a', 33); tooLong[33] = '\0';
  char invalid[256];
  snprintf(invalid, sizeof(invalid), "{\"v\":1,\"seq\":1,\"event_id\":\"e\",\"agent\":\"p\",\"session\":\"%s\",\"event\":\"session_start\",\"timestamp\":1}\n", tooLong);
  feed(protocol, invalid);
  assert(protocol.stats().validEvents == 0 && protocol.stats().invalidEvents == 1);
}

static void testBurstInLoopSizedChunks() {
  ConstellationEngine scene; scene.begin(47);
  EventEngine engine(scene); SerialProtocol protocol(engine);
  const char* burst =
    "{\"v\":1,\"seq\":1,\"event_id\":\"b1\",\"agent\":\"p\",\"session\":\"s1\",\"event\":\"session_start\",\"timestamp\":1}\n"
    "{\"v\":1,\"seq\":2,\"event_id\":\"b2\",\"agent\":\"p\",\"session\":\"s2\",\"event\":\"session_start\",\"timestamp\":2}\n"
    "{\"v\":1,\"seq\":3,\"event_id\":\"b3\",\"agent\":\"p\",\"session\":\"s3\",\"event\":\"session_start\",\"timestamp\":3}\n";
  const size_t total = strlen(burst);
  for (size_t offset = 0; offset < total; offset += SerialProtocol::kMaximumBytesPerLoop) {
    size_t count = total - offset;
    if (count > SerialProtocol::kMaximumBytesPerLoop) count = SerialProtocol::kMaximumBytesPerLoop;
    for (size_t i = 0; i < count; ++i) protocol.feedByte(static_cast<uint8_t>(burst[offset + i]));
  }
  assert(protocol.stats().receivedBytes == total);
  assert(protocol.stats().receivedLines == 3 && protocol.stats().validEvents == 3);
  assert(engine.sessionCount() == 3);
}

static void testSemanticWireToRenderMemory() {
  ConstellationEngine scene;scene.begin();EventEngine engine(scene);SerialProtocol protocol(engine);
  feed(protocol,"{\"v\":1,\"seq\":1,\"event_id\":\"s\",\"agent\":\"test\",\"session\":\"s\",\"event\":\"session_start\",\"timestamp\":0}\n");
  feed(protocol,"{\"v\":1,\"seq\":2,\"event_id\":\"a\",\"agent\":\"test\",\"session\":\"s\",\"agent_id\":\"a\",\"event\":\"agent_start\",\"timestamp\":0}\n");
  const char* categories[]={"read","search","write","edit","shell","other"};
  const visual_config::RGB colors[]={{0,123,255},{0,229,255},{255,173,50},{255,173,50},{255,220,40},{216,112,255}};
  for(unsigned category=0;category<6;++category) {
    char line[384];
    snprintf(line,sizeof(line),"{\"v\":1,\"seq\":%u,\"event_id\":\"start%u\",\"agent\":\"test\",\"session\":\"s\",\"agent_id\":\"a\",\"tool_id\":\"t%u\",\"tool\":\"%s\",\"event\":\"tool_start\",\"timestamp\":0}\n",3+category*2,category,category,categories[category]);
    feed(protocol,line);
    const StarNode* tool=nullptr;
    for(uint8_t i=0;i<scene.nodeCount();++i) if(scene.nodes()[i].active && !scene.nodes()[i].removing && scene.nodes()[i].role==NodeRole::TOOL) tool=&scene.nodes()[i];
    assert(tool && tool->color.r==colors[category].r && tool->color.g==colors[category].g && tool->color.b==colors[category].b);
    const auto prepared=visual_render::saturate(tool->color,visual_config::kOperationalSaturation);
    const uint16_t pixel=visual_render::rgb565(prepared,.6f);
    assert(pixel);
    snprintf(line,sizeof(line),"{\"v\":1,\"seq\":%u,\"event_id\":\"done%u\",\"agent\":\"test\",\"session\":\"s\",\"agent_id\":\"a\",\"tool_id\":\"t%u\",\"event\":\"tool_complete\",\"timestamp\":0}\n",4+category*2,category,category);
    feed(protocol,line);
    for(unsigned step=0;step<300;++step) scene.update(1.f/30);
    assert(tool->active && tool->removing);
    assert(pixel==visual_render::rgb565(visual_render::saturate(tool->color,visual_config::kOperationalSaturation),.6f));
  }
  assert(engine.stats().accepted==14 && protocol.stats().eventEngineRejected==0);
}

static void testIdentityCapacityAccounting() {
  ConstellationEngine scene; scene.begin();EventEngine engine(scene);SerialProtocol protocol(engine);
  char line[384];uint32_t seq=1;
  for(unsigned s=1;s<=5;++s) {
    snprintf(line,sizeof(line),"{\"v\":1,\"seq\":%u,\"event_id\":\"e%u\",\"agent\":\"p\",\"session\":\"s%u\",\"event\":\"session_start\",\"timestamp\":1}\n",seq,seq,s);++seq;feed(protocol,line);
  }
  assert(protocol.stats().identityCapacity==1 && protocol.stats().rejectedByReason[14]==1);
  for(unsigned a=1;a<=13;++a) {
    snprintf(line,sizeof(line),"{\"v\":1,\"seq\":%u,\"event_id\":\"e%u\",\"agent\":\"p\",\"session\":\"s1\",\"agent_id\":\"a%u\",\"event\":\"agent_start\",\"timestamp\":1}\n",seq,seq,a);++seq;feed(protocol,line);
  }
  assert(protocol.stats().identityCapacity==2 && protocol.stats().rejectedByReason[15]==1);
  for(unsigned t=1;t<=17;++t) {
    snprintf(line,sizeof(line),"{\"v\":1,\"seq\":%u,\"event_id\":\"e%u\",\"agent\":\"p\",\"session\":\"s1\",\"agent_id\":\"a1\",\"tool_id\":\"t%u\",\"event\":\"tool_start\",\"timestamp\":1}\n",seq,seq,t);++seq;feed(protocol,line);
  }
  assert(protocol.stats().identityCapacity==3 && protocol.stats().rejectedByReason[16]==1);
  assert(engine.sessionCount()==4 && engine.agentCount()==12 && engine.toolCount()==16);
  assert(protocol.stats().parserAccepted==35 && protocol.stats().validEvents==32);
  feed(protocol,"{\"v\":1,\"seq\":100,\"event_id\":\"end\",\"agent\":\"p\",\"session\":\"s1\",\"event\":\"session_complete\",\"timestamp\":1}\n");
  assert(engine.toolCount()==0 && engine.agentCount()==0 && engine.sessionCount()==3);
}

int main() {
  testIdentityCapacityAccounting();
  testSemanticWireToRenderMemory();
  testFragmentedAndMultipleLines();
  testLifecycleCorrelationAndProviders();
  testMinimalFixtureCreatesVisibleGraphEntities();
  testValidationAndRecovery();
  testMaximumLengthAndIdentifierRejection();
  testBurstInLoopSizedChunks();
  puts("SerialProtocol native tests passed");
}
