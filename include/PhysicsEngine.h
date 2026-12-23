#pragma once

#include "GraphEngine.h"

struct PhysicsStepStats {
  uint32_t completedSteps;
  uint32_t droppedCatchUpSteps;
  float maximumSpeed;
};

class PhysicsEngine {
public:
  void reset();
  void recordDroppedSteps(uint32_t count) { stats_.droppedCatchUpSteps += count; }
  void step(GraphEngine& graph, float dtSeconds, float sceneTimeSeconds);
  const PhysicsStepStats& stats() const { return stats_; }

private:
  PhysicsStepStats stats_{};
};
