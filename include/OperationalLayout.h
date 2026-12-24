#pragma once
#include "GraphEngine.h"
#include <math.h>

namespace operational_layout {
inline float glowRadius(NodeRole role) {
  return role == NodeRole::SESSION ? visual_config::kSessionGlowRadius
       : role == NodeRole::PRIMARY ? visual_config::kMainAgentGlowRadius
       : role == NodeRole::TOOL ? visual_config::kToolGlowRadius : visual_config::kAgentGlowRadius;
}
inline VisualPosition anchor(uint8_t slot) {
  const VisualPosition anchors[4] = {{72,64},{248,64},{72,176},{248,176}};
  return anchors[slot % 4];
}
inline float clearance(const GraphEngine& graph, VisualPosition p, float radius) {
  float gap = fminf(fminf(p.x-radius,319-p.x-radius), fminf(p.y-radius,239-p.y-radius));
  for(uint8_t i=0;i<visual_config::kMaxNodes;++i) {
    const auto& n=graph.nodes()[i];
    if(!n.active || n.layer != NodeLayer::OPERATIONAL) continue;
    const float dx=p.x-n.position.x, dy=p.y-n.position.y;
    gap=fminf(gap,sqrtf(dx*dx+dy*dy)-radius-glowRadius(n.role)-visual_config::kOperationalHaloGap);
  }
  return gap;
}
inline VisualPosition place(const GraphEngine& graph, VisualPosition center, NodeRole role, uint32_t id) {
  const float halo=glowRadius(role);
  VisualPosition best=center;
  float bestGap=-10000;
  // Bounded angular search, including retained traces as occupied space.
  for(uint8_t ring=0;ring<5;++ring) {
    const float distance=visual_config::kOperationalSpawnMinimum + ring*visual_config::kOperationalSpawnStep;
    for(uint8_t direction=0;direction<16;++direction) {
      const float angle=((direction + id%16)%16)*0.3926990817f;
      VisualPosition p={center.x+cosf(angle)*distance,center.y+sinf(angle)*distance};
      if(p.x<halo+2 || p.x>317-halo || p.y<halo+2 || p.y>237-halo) continue;
      const float gap=clearance(graph,p,halo);
      if(gap>bestGap) {best=p;bestGap=gap;}
      if(gap>=0) return p;
    }
  }
  // Crowded clusters can spill into free screen area without moving existing nodes.
  for(float y=20;y<=220;y+=20) for(float x=20;x<=300;x+=20) {
    VisualPosition p={x,y};
    const float gap=clearance(graph,p,halo);
    if(gap>bestGap) {best=p;bestGap=gap;}
  }
  return best; // Best available bounded clearance if the full display is crowded.
}
inline uint8_t clusterCount(const GraphEngine& graph) {
  bool occupied[4]={};
  for(uint8_t i=0;i<visual_config::kMaxNodes;++i) {
    const auto& node=graph.nodes()[i];
    if(node.active && node.layer==NodeLayer::OPERATIONAL && node.clusterId>=3 && node.clusterId<7) occupied[node.clusterId-3]=true;
  }
  uint8_t count=0; for(bool present:occupied) count+=present;
  return count;
}
inline float minimumSeparation(const GraphEngine& graph) {
  float result=1000;
  for(uint8_t i=0;i<visual_config::kMaxNodes;++i) {
    const auto& a=graph.nodes()[i];
    if(!a.active || a.layer!=NodeLayer::OPERATIONAL) continue;
    for(uint8_t j=i+1;j<visual_config::kMaxNodes;++j) {
      const auto& b=graph.nodes()[j];
      if(!b.active || b.layer!=NodeLayer::OPERATIONAL) continue;
      const float dx=a.position.x-b.position.x,dy=a.position.y-b.position.y;
      result=fminf(result,sqrtf(dx*dx+dy*dy));
    }
  }
  return result==1000 ? 0 : result;
}
}
