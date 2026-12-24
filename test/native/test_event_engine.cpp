#include "EventEngine.h"
#include "VisualRenderData.h"
#include "OperationalLayout.h"
#include <assert.h>
#include <stdio.h>
#include <initializer_list>

static NormalizedEvent make(uint32_t eventId, EventKind kind, uint32_t session,
                            uint32_t agent = 0, uint32_t tool = 0) {
  return {eventId, kind, session, agent, tool, 0, ToolCategory::OTHER};
}

static void acceptedCount(void* context, const NormalizedEvent&) {
  ++*static_cast<uint32_t*>(context);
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
  for (uint16_t i = 0; i < 2000; ++i) scene.update(1.0f / 30.0f);
  assert(scene.activeNodeCount(NodeLayer::OPERATIONAL) == 0);
  assert(scene.activeNodeCount(NodeLayer::AMBIENT) == visual_config::kAmbientNodeCapacity);
  assert(scene.activeSemanticEffectCount() == 0);
}

static void testVisualRecovery() {
  ConstellationEngine scene; scene.begin(); EventEngine engine(scene);
  assert(scene.activeParticleCount() == visual_config::kInitialParticles);
  const auto& ambientEdge = scene.connections()[0];
  const auto* from = scene.graph().findNode(ambientEdge.sourceNodeId);
  const auto* to = scene.graph().findNode(ambientEdge.destinationNodeId);
  assert(visual_render::rgb565(from->color, visual_render::connectionBrightness(ambientEdge, *from, *to, 1)) != 0);
  assert(visual_render::particleEdge(scene.graph(), scene.particles()[0]));
  uint32_t id=1;
  assert(engine.process(make(id++, EventKind::SESSION_STARTED, 1)));
  assert(engine.process(make(id++, EventKind::AGENT_STARTED, 1, 2)));
  for (int step=0; step<40; ++step) scene.update(1.0f/30);
  assert(engine.process(make(id++, EventKind::PROMPT_RECEIVED, 1, 2)));
  assert(scene.lastSemanticColor().r == 181 && scene.lastSemanticColor().b == 255);
  const visual_config::RGB expected[]={{216,112,255},{0,123,255},{255,173,50},{255,173,50},{255,220,40},{0,229,255}};
  for (uint8_t category=0; category<6; ++category) {
    auto event=make(id++, EventKind::TOOL_STARTED, 1, 2, 10+category);
    event.toolCategory=static_cast<ToolCategory>(category);
    assert(engine.process(event));
    const StarNode* tool=nullptr;
    for (uint8_t i=0;i<scene.nodeCount();++i) if(scene.nodes()[i].active && !scene.nodes()[i].removing && scene.nodes()[i].role==NodeRole::TOOL) tool=&scene.nodes()[i];
    assert(tool && tool->color.r==expected[category].r && tool->color.g==expected[category].g && tool->color.b==expected[category].b);
    for(int step=0;step<40;++step) scene.update(1.0f/30);
    bool visibleEdge=false;
    for(uint8_t i=0;i<scene.connectionCount();++i) {
      const auto& e=scene.connections()[i];
      if(e.active && e.destinationNodeId==tool->id) {
        const auto* parent=scene.graph().findNode(e.sourceNodeId);
        assert(parent && parent->layer==tool->layer);
        visibleEdge=visual_render::rgb565(parent->color, visual_render::connectionBrightness(e,*parent,*tool,1))!=0;
      }
    }
    assert(visibleEdge);
    event.eventId=id++; event.kind=category==4 ? EventKind::TOOL_FAILED : EventKind::TOOL_COMPLETED;
    assert(engine.process(event));
    assert(scene.activeSemanticEffectCount()>0);
    assert(scene.lastSemanticColor().r == 255);
    assert(scene.lastSemanticColor().g == (category==4 ? 38 : 255));
    const auto* parent = scene.graph().findNode(tool->parentId);
    assert(parent && parent->color.r == 181 && parent->color.b == 255);
    assert(tool->color.r==expected[category].r);
    for(int step=0;step<45;++step) scene.update(1.0f/30);
  }
  for (auto kind : {EventKind::AGENT_COMPLETED, EventKind::AGENT_FAILED}) {
    auto event=make(id++, EventKind::AGENT_STARTED,1,50);
    event.parentAgentId=2; assert(engine.process(event));
    const StarNode* child=nullptr;
    for(uint8_t i=0;i<scene.nodeCount();++i) if(scene.nodes()[i].active && !scene.nodes()[i].removing && scene.nodes()[i].color.r==255 && scene.nodes()[i].color.b==230) child=&scene.nodes()[i];
    assert(child);
    assert(engine.process(make(id++,kind,1,50)));
    assert(child->removing);
    bool effectFound=false;
    for(uint8_t i=0;i<visual_config::kMaximumSemanticEffects;++i) {
      const auto& effect=scene.semanticEffects()[i];
      if(effect.active && effect.nodeId==child->id) {
        effectFound=effect.color.r==255 && effect.color.g==(kind==EventKind::AGENT_FAILED ? 38 : 255);
        assert(visual_render::rgb565(effect.color,effect.intensity)!=0);
      }
    }
    assert(effectFound);
    for(int step=0;step<60;++step) scene.update(1.0f/30);
  }
  assert(engine.process(make(id++,EventKind::SESSION_COMPLETED,1)));
  assert(scene.activeSemanticEffectCount()>0);
  assert(engine.stats().acceptedByType[3]==6);
}

static void testVisualMemoryTimingAndReclamation() {
  GraphEngine graph;
  NodeSeed seed={{80,80},{0,0},2,{255,173,50},0.7f,0,0.7f,0,3,0,NodeRole::TOOL,NodeLayer::OPERATIONAL};
  const NodeId id=graph.addNode(seed);
  graph.advanceLifetimes(1.5f,2.1f,1.5f);
  assert(graph.findNode(id)->opacity==1);
  assert(graph.completeNode(id,15));
  graph.advanceLifetimes(1.5f,2.1f,1.5f); // Minimum three seconds since birth.
  assert(graph.findNode(id)->opacity==1);
  graph.advanceLifetimes(1,2.1f,1.5f);
  assert(graph.findNode(id)->opacity > .599f && graph.findNode(id)->opacity < .601f);
  graph.advanceLifetimes(30,2.1f,1.5f);
  assert(graph.findNode(id)->opacity > .599f);
  graph.advanceLifetimes(7.5f,2.1f,1.5f);
  assert(graph.findNode(id)->opacity > .299f && graph.findNode(id)->opacity < .301f);
  graph.advanceLifetimes(7.6f,2.1f,1.5f);
  assert(!graph.findNode(id));
  const NodeId root=graph.addNode(seed,true);
  seed.parentId=root;
  const NodeId child=graph.addNode(seed,true);
  const ConnectionId link=graph.addConnection(root,child,.85f,0);
  assert(graph.completeNode(root,20));
  graph.advanceLifetimes(80,2.1f,1.5f);
  assert(graph.findNode(root) && graph.findNode(child) && graph.findConnection(link));
  assert(graph.reclaimOldestCompleted()); // Pressure may truncate history, never active children.
  assert(!graph.findNode(root) && graph.findNode(child) && !graph.findConnection(link));
  assert(graph.findNode(child)->parentId == kNoNodeId);
  assert(graph.completeNode(child,15));
  seed.parentId=0;
  const NodeId history=graph.addNode(seed,true);
  assert(graph.completeNode(history,15));
  for(uint8_t i=graph.activeNodeCount(NodeLayer::OPERATIONAL);i<visual_config::kOperationalNodeCapacity;++i) assert(graph.addNode(seed,true));
  const NodeId replacement=graph.addNode(seed,true);
  assert(replacement && !graph.findNode(child)); // Oldest completed trace reclaimed first.
  graph.advanceLifetimes(3.1f,2.1f,1.5f);
  assert(graph.addNode(seed,true)); // Mature history reclaimed before rejection.
  assert(!graph.addNode(seed,true)); // Only active entities remain.
}

static void testRapidToolsAndMemoryPressure() {
  ConstellationEngine scene; scene.begin(); EventEngine engine(scene);
  assert(engine.process(make(1,EventKind::SESSION_STARTED,1)));
  assert(engine.process(make(2,EventKind::AGENT_STARTED,1,2)));
  for(uint32_t n=0;n<80;++n) {
    assert(engine.process(make(3+n*2,EventKind::TOOL_STARTED,1,2,100+n)));
    const StarNode* tool=nullptr;
    for(uint8_t i=0;i<scene.nodeCount();++i) if(scene.nodes()[i].active && !scene.nodes()[i].removing && scene.nodes()[i].role==NodeRole::TOOL) tool=&scene.nodes()[i];
    assert(tool);
    const NodeId toolId=tool->id;
    assert(engine.process(make(4+n*2,EventKind::TOOL_COMPLETED,1,2,100+n)));
    assert(engine.toolCount()==0 && engine.sessionCount()==1 && engine.agentCount()==1);
    assert(scene.graph().findNode(toolId) && tool->parentId);
    bool edgeFound=false;
    for(uint8_t i=0;i<scene.connectionCount();++i) {
      const auto& edge=scene.connections()[i];
      if(edge.active && edge.destinationNodeId==toolId) {
        edgeFound=true;
        assert(!scene.emitOperationalParticle(edge.id,tool->color));
      }
    }
    assert(edgeFound);
    scene.update(0.1f);
    assert(scene.activeNodeCount(NodeLayer::OPERATIONAL)<=visual_config::kOperationalNodeCapacity);
  }
  assert(engine.stats().capacityDrops==0);
}

static void testBurstMinimumLifetime() {
  // Every interval includes real starts/ends, retaining graph state while
  // immediately freeing logical tool correlation. No graphical tuning is used.
  for (float interval : {.02f, .1f, .25f, .5f, 1.0f}) {
    ConstellationEngine scene; scene.begin(); EventEngine engine(scene);
    uint32_t seq=1;
    assert(engine.process(make(seq++,EventKind::SESSION_STARTED,1)));
    assert(engine.process(make(seq++,EventKind::AGENT_STARTED,1,2)));
    for (uint32_t t=0;t<100;++t) {
      if (!engine.process(make(seq++,EventKind::TOOL_STARTED,1,2,100+t))) {
        assert(interval==.02f && scene.graph().stats().minimumLifetimeProtected>0);
        for(float elapsed=0;elapsed<interval*2;elapsed+=.01f) scene.update(.01f);
        continue;
      }
      NodeId newest=0;
      for (uint8_t i=0;i<scene.nodeCount();++i)
        if (scene.nodes()[i].active && !scene.nodes()[i].removing && scene.nodes()[i].role==NodeRole::TOOL) newest=scene.nodes()[i].id;
      // Advance with a bounded step rather than the scene's catch-up clamp.
      for(float elapsed=0;elapsed<interval;elapsed+=.01f) scene.update(.01f);
      assert(engine.process(make(seq++,EventKind::TOOL_COMPLETED,1,2,100+t)));
      assert(engine.toolCount()==0);
      const auto* node=scene.graph().findNode(newest);
      assert(node && node->removing && node->parentId);
      for(float elapsed=0;elapsed<interval;elapsed+=.01f) scene.update(.01f);
    }
    assert((engine.stats().capacityDrops>0)==(interval==.02f));
    assert(scene.graph().stats().reclaimed>0 || interval>=.5f);
    printf("Tool interval %.0fms: %u starts accepted, %u capacity rejected, %u traces reclaimed\n",
           interval*1000, engine.stats().acceptedByType[3],engine.stats().capacityDrops,scene.graph().stats().reclaimed);
    assert(engine.process(make(seq++,EventKind::SESSION_COMPLETED,1)));
    for(int tick=0;tick<6000;++tick) scene.update(.01f);
    assert(scene.activeNodeCount(NodeLayer::OPERATIONAL)==0);
  }
  // An unbounded producer cannot fit forty protected births in three seconds.
  // Report the rejection rather than erasing a tool before it can be seen.
  ConstellationEngine scene; scene.begin(); EventEngine engine(scene);
  uint32_t seq=1;
  assert(engine.process(make(seq++,EventKind::SESSION_STARTED,1)));
  assert(engine.process(make(seq++,EventKind::AGENT_STARTED,1,2)));
  NodeId first=0;
  for(uint32_t t=0;t<38;++t) {
    assert(engine.process(make(seq++,EventKind::TOOL_STARTED,1,2,100+t)));
    if(!t) for(uint8_t i=0;i<scene.nodeCount();++i) if(scene.nodes()[i].active && scene.nodes()[i].role==NodeRole::TOOL) first=scene.nodes()[i].id;
    assert(engine.process(make(seq++,EventKind::TOOL_COMPLETED,1,2,100+t)));
    scene.update(.02f);
  }
  assert(!engine.process(make(seq++,EventKind::TOOL_STARTED,1,2,999)));
  assert(scene.graph().findNode(first) && scene.graph().stats().reclaimed==0);
  assert(scene.graph().stats().minimumLifetimeProtected==1 && engine.stats().capacityDrops==1);
  for(int tick=0;tick<310;++tick) scene.update(.01f);
  assert(engine.process(make(seq++,EventKind::TOOL_STARTED,1,2,999)));
  assert(!scene.graph().findNode(first) && engine.toolCount()==1);
  assert(scene.graph().stats().reclaimed==1);
  assert(scene.graph().completedNodeCount()==37);
  assert(scene.graph().stats().nodesCreated==41);
  assert(scene.effectStats().applied>0 && scene.effectStats().replaced>0);
  assert(scene.effectStats().particlesCapacityDropped>0);
}

static void testGalaxyPlacementAndAnchors() {
  ConstellationEngine scene; scene.begin(); EventEngine engine(scene);
  uint32_t seq=1;
  for(uint32_t session=1;session<=2;++session) {
    assert(engine.process(make(seq++,EventKind::SESSION_STARTED,session)));
    assert(engine.process(make(seq++,EventKind::AGENT_STARTED,session,session*100)));
    for(uint32_t tool=1;tool<=4;++tool) {
      auto event=make(seq++,EventKind::TOOL_STARTED,session,session*100,session*1000+tool);
      event.toolCategory=static_cast<ToolCategory>(tool);
      assert(engine.process(event));
    }
  }
  const StarNode* roots[2]={}; uint8_t rootCount=0;
  for(uint8_t i=0;i<scene.nodeCount();++i) if(scene.nodes()[i].active && scene.nodes()[i].role==NodeRole::SESSION) roots[rootCount++]=&scene.nodes()[i];
  assert(rootCount==2 && fabsf(roots[0]->home.x-roots[1]->home.x)>150);
  assert(operational_layout::clusterCount(scene.graph())==2);
  assert(operational_layout::minimumSeparation(scene.graph())>20);
  for(uint16_t step=0;step<1800;++step) scene.update(1.0f/30);
  assert(operational_layout::minimumSeparation(scene.graph())>18);
  assert(fabsf(roots[0]->position.x-roots[1]->position.x)>150);
  for(uint8_t i=0;i<scene.nodeCount();++i) {
    const auto& n=scene.nodes()[i];
    if(!n.active || n.layer!=NodeLayer::OPERATIONAL) continue;
    const float halo=operational_layout::glowRadius(n.role);
    assert(n.position.x>=halo && n.position.x<=320-halo && n.position.y>=halo && n.position.y<=240-halo);
    const auto color=visual_render::saturate(n.color,visual_config::kOperationalSaturation);
    assert(visual_render::rgb565(color,1)!=0);
    if(n.role==NodeRole::TOOL) {
      assert(n.parentId);
      const auto* parent=scene.graph().findNode(n.parentId);
      assert(parent && parent->role==NodeRole::PRIMARY && parent->clusterId==n.clusterId);
      bool linked=false;
      for(uint8_t j=0;j<scene.connectionCount();++j) {
        const auto& edge=scene.connections()[j];
        if(edge.active && edge.sourceNodeId==n.parentId && edge.destinationNodeId==n.id) linked=true;
      }
      assert(linked);
    }
  }
  assert(engine.process(make(seq++,EventKind::SESSION_STARTED,3)));
  assert(engine.process(make(seq++,EventKind::SESSION_COMPLETED,1)));
  assert(engine.process(make(seq++,EventKind::SESSION_STARTED,4)));
  // Count-based allocation used to duplicate session 3's cluster here.
  bool liveClusters[4]={};
  for(uint8_t i=0;i<scene.nodeCount();++i) {
    const auto& n=scene.nodes()[i];
    if(n.active && !n.removing && n.role==NodeRole::SESSION) {
      assert(!liveClusters[n.clusterId-3]);liveClusters[n.clusterId-3]=true;
    }
  }
}

int main() {
  testBurstMinimumLifetime();
  testGalaxyPlacementAndAnchors();
  testVisualMemoryTimingAndReclamation();
  testRapidToolsAndMemoryPressure();
  testVisualRecovery();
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

  ConstellationEngine callbackScene;
  callbackScene.begin(0x4567U);
  EventEngine callbackEngine(callbackScene);
  uint32_t callbackCount = 0;
  callbackEngine.setAcceptedEventCallback(acceptedCount, &callbackCount);
  const NormalizedEvent session = make(700, EventKind::SESSION_STARTED, 77);
  assert(callbackEngine.process(session));
  assert(!callbackEngine.process(session)); // Duplicate must not create LED activity.
  assert(!callbackEngine.process(make(701, EventKind::AGENT_STARTED, 999, 88)));
  assert(callbackCount == 1);
  puts("EventEngine native tests passed");
}
