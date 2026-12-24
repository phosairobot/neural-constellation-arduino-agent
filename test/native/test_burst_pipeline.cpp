// Timed host verification of the actual firmware pipeline, not LCD perception.
#include "SerialProtocol.h"
#include <assert.h>
#include <stdio.h>
#include <fstream>
#include <string>
#include <vector>

struct Protected { NodeId id; float age; };
static std::vector<Protected> young(const GraphEngine& graph) {
  std::vector<Protected> result;
  for(uint8_t i=0;i<visual_config::kMaxNodes;++i) {
    const auto& node=graph.nodes()[i];
    if(node.active && node.layer==NodeLayer::OPERATIONAL && node.ageSeconds<3)
      result.push_back({node.id,node.ageSeconds});
  }
  return result;
}
static void retained(const GraphEngine& graph,const std::vector<Protected>& nodes,float elapsed) {
  for(const auto& node:nodes) if(node.age+elapsed<3) assert(graph.findNode(node.id));
}
int main(int argc,char** argv) {
  assert(argc==2); ConstellationEngine scene;scene.begin();EventEngine engine(scene);SerialProtocol protocol(engine);
  std::ifstream input(argv[1]); assert(input.good());std::string line;uint64_t previous=0;uint32_t count=0;
  while(std::getline(input,line)) {
    StaticJsonDocument<768> event;assert(!deserializeJson(event,line));
    const uint64_t now=event["timestamp"].as<uint64_t>();assert(now>=previous);
    for(float elapsed=0;elapsed<(now-previous)/1000.0f;elapsed+=.01f) {
      const auto protectedNodes=young(scene.graph());scene.update(.01f);retained(scene.graph(),protectedNodes,.01f);
    }
    previous=now;
    const auto protectedNodes=young(scene.graph());
    const auto created=scene.graph().stats().nodesCreated;
    const auto links=scene.graph().stats().connectionsCreated;
    const auto applied=scene.effectStats().applied;
    for(unsigned char c:line) protocol.feedByte(c);
    protocol.feedByte('\n');
    ++count;assert(protocol.stats().validEvents==count);assert(engine.stats().accepted==count);
    retained(scene.graph(),protectedNodes,0);
    const std::string kind=event["event"].as<const char*>();
    const bool start=kind=="session_start" || kind=="agent_start" || kind=="tool_start";
    assert(scene.graph().stats().nodesCreated==created+(start ? 1U : 0U));
    assert(scene.graph().stats().connectionsCreated==links+(start && kind!="session_start" ? 1U : 0U));
    assert(scene.effectStats().applied==applied+1);
    if(!start) assert(scene.graph().stats().nodesCreated==created);
    assert(engine.toolCount()<=16 && engine.agentCount()<=12);
    assert(scene.activeNodeCount(NodeLayer::OPERATIONAL)<=40);
    assert(scene.activeConnectionCount(NodeLayer::OPERATIONAL)<=46);
  }
  assert(count>300 && protocol.stats().parserAccepted==count);
  assert(engine.sessionCount()==0 && engine.agentCount()==0 && engine.toolCount()==0);
  assert(scene.graph().stats().reclaimed>0);
  for(int step=0;step<6500;++step) scene.update(.01f);
  assert(scene.activeNodeCount(NodeLayer::OPERATIONAL)==0);
  assert(scene.activeSemanticEffectCount()==0);
  printf("Timed burst: %u accepted; %u created, %u reclaimed, %u capacity rejected; minimum lifetime, graph mutations, effects and cleanup passed\n",
         count,scene.graph().stats().nodesCreated,scene.graph().stats().reclaimed,engine.stats().capacityDrops);
}
