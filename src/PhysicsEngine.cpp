#include "PhysicsEngine.h"
#include "OperationalLayout.h"

#include "PhysicsConfig.h"
#include <math.h>

namespace {
float clamp(float value, float low, float high) {
  if (value < low) return low;
  if (value > high) return high;
  return value;
}
}

void PhysicsEngine::reset() {
  stats_ = PhysicsStepStats{};
}

void PhysicsEngine::step(GraphEngine& graph, float dtSeconds, float sceneTimeSeconds) {
  if (!isfinite(dtSeconds) || dtSeconds <= 0.0f) return;
  StarNode* nodes = graph.mutableNodes();
  float accelerationX[visual_config::kMaxNodes] = {};
  float accelerationY[visual_config::kMaxNodes] = {};

  Connection* connections = graph.mutableConnections();
  for (uint8_t i = 0; i < visual_config::kMaxConnections; ++i) {
    Connection& edge = connections[i];
    if (!edge.active) continue;
    const int16_t sourceIndex = graph.findNodeIndex(edge.sourceNodeId);
    const int16_t destinationIndex = graph.findNodeIndex(edge.destinationNodeId);
    if (sourceIndex < 0 || destinationIndex < 0) {
      edge.active = false;
      continue;
    }
    const StarNode& source = nodes[sourceIndex];
    const StarNode& destination = nodes[destinationIndex];
    float dx = destination.position.x - source.position.x;
    float dy = destination.position.y - source.position.y;
    float distanceSquared = dx * dx + dy * dy;
    if (distanceSquared < 0.0001f) distanceSquared = 0.0001f;
    const float distance = sqrtf(distanceSquared);
    const float spring = (distance - edge.restLength) * (edge.layer == NodeLayer::OPERATIONAL ? physics_config::kOperationalSpringStrength : physics_config::kSpringStrength) * edge.opacity;
    const float forceX = dx / distance * spring;
    const float forceY = dy / distance * spring;
    accelerationX[sourceIndex] += forceX;
    accelerationY[sourceIndex] += forceY;
    accelerationX[destinationIndex] -= forceX;
    accelerationY[destinationIndex] -= forceY;
    const float wave = 0.82f + 0.18f * sinf(sceneTimeSeconds * 0.43f + edge.pulsePhase);
    const float nodeEnergy = 0.68f + 0.16f * (source.energy + destination.energy);
    const float goal = edge.baseEnergy * wave * nodeEnergy;
    edge.energy += (goal - edge.energy) * (1.0f - expf(-dtSeconds * 1.4f));
  }

  const float repelDistanceSquared = physics_config::kRepulsionDistance * physics_config::kRepulsionDistance;
  for (uint8_t i = 0; i < visual_config::kMaxNodes; ++i) {
    if (!nodes[i].active || (nodes[i].removing && nodes[i].layer == NodeLayer::AMBIENT)) continue;
    for (uint8_t j = i + 1; j < visual_config::kMaxNodes; ++j) {
      if (!nodes[j].active || (nodes[j].removing && nodes[j].layer == NodeLayer::AMBIENT)) continue;
      if (nodes[j].layer != nodes[i].layer) continue;
      float dx = nodes[j].position.x - nodes[i].position.x;
      float dy = nodes[j].position.y - nodes[i].position.y;
      float distanceSquared = dx * dx + dy * dy;
      const bool operational = nodes[i].layer == NodeLayer::OPERATIONAL;
      const float repelDistance = operational ? operational_layout::glowRadius(nodes[i].role) + operational_layout::glowRadius(nodes[j].role) + visual_config::kOperationalHaloGap : physics_config::kRepulsionDistance;
      if (distanceSquared >= (operational ? repelDistance*repelDistance : repelDistanceSquared)) continue;
      if (distanceSquared < 0.0001f) {
        const uint8_t direction = static_cast<uint8_t>((nodes[i].id ^ nodes[j].id) & 3U);
        dx = direction == 0 ? 1.0f : direction == 1 ? -1.0f : 0.0f;
        dy = direction == 2 ? 1.0f : direction == 3 ? -1.0f : 0.0f;
        distanceSquared = 1.0f;
      }
      const float distance = sqrtf(distanceSquared);
      const float magnitude = (repelDistance - distance) *
                              (operational ? physics_config::kOperationalRepulsionStrength : physics_config::kRepulsionStrength) / repelDistance;
      const float forceX = dx / distance * magnitude;
      const float forceY = dy / distance * magnitude;
      accelerationX[i] -= forceX;
      accelerationY[i] -= forceY;
      accelerationX[j] += forceX;
      accelerationY[j] += forceY;
    }
  }

  for (uint8_t i = 0; i < visual_config::kMaxNodes; ++i) {
    StarNode& node = nodes[i];
    if (!node.active || node.removing) continue;
    if (node.layer == NodeLayer::OPERATIONAL) {
      accelerationX[i] += (node.home.x-node.position.x)*physics_config::kOperationalHomeAttraction;
      accelerationY[i] += (node.home.y-node.position.y)*physics_config::kOperationalHomeAttraction;
    } else if (node.clusterId != kNoClusterId) {
      float centerX = 0.0f;
      float centerY = 0.0f;
      uint8_t members = 0;
      for (uint8_t j = 0; j < visual_config::kMaxNodes; ++j) {
        if (!nodes[j].active || nodes[j].removing || nodes[j].clusterId != node.clusterId ||
            nodes[j].layer != node.layer) continue;
        centerX += nodes[j].position.x;
        centerY += nodes[j].position.y;
        ++members;
      }
      if (members > 1) {
        centerX /= members;
        centerY /= members;
        accelerationX[i] += (centerX - node.position.x) * physics_config::kClusterAttraction;
        accelerationY[i] += (centerY - node.position.y) * physics_config::kClusterAttraction;
      }
    }

    if (node.position.x < physics_config::kBoundaryMargin)
      accelerationX[i] += (physics_config::kBoundaryMargin - node.position.x) * physics_config::kBoundaryStrength;
    else if (node.position.x > physics_config::kCanvasWidth - physics_config::kBoundaryMargin)
      accelerationX[i] -= (node.position.x - (physics_config::kCanvasWidth - physics_config::kBoundaryMargin)) * physics_config::kBoundaryStrength;
    if (node.position.y < physics_config::kBoundaryMargin)
      accelerationY[i] += (physics_config::kBoundaryMargin - node.position.y) * physics_config::kBoundaryStrength;
    else if (node.position.y > physics_config::kCanvasHeight - physics_config::kBoundaryMargin)
      accelerationY[i] -= (node.position.y - (physics_config::kCanvasHeight - physics_config::kBoundaryMargin)) * physics_config::kBoundaryStrength;

    const float accelerationMagnitudeSquared = accelerationX[i] * accelerationX[i] + accelerationY[i] * accelerationY[i];
    if (accelerationMagnitudeSquared > 625.0f) {
      const float scale = 25.0f / sqrtf(accelerationMagnitudeSquared);
      accelerationX[i] *= scale;
      accelerationY[i] *= scale;
    }
    const float damping = expf(-(node.layer == NodeLayer::OPERATIONAL ? physics_config::kOperationalDamping : physics_config::kVelocityDamping) * dtSeconds);
    const float motionScale = node.layer == NodeLayer::AMBIENT
                                  ? visual_config::kAmbientMotionSpeed : 1.0f;
    node.velocity.x = (node.velocity.x + accelerationX[i] * dtSeconds * motionScale) * damping;
    node.velocity.y = (node.velocity.y + accelerationY[i] * dtSeconds * motionScale) * damping;
    const float speedSquared = node.velocity.x * node.velocity.x + node.velocity.y * node.velocity.y;
    if (speedSquared > physics_config::kMaximumVelocity * physics_config::kMaximumVelocity) {
      const float scale = physics_config::kMaximumVelocity / sqrtf(speedSquared);
      node.velocity.x *= scale;
      node.velocity.y *= scale;
    }
    const float wobble = 0.22f * sinf(sceneTimeSeconds * 0.29f + node.pulsePhase);
    node.position.x += (node.velocity.x + wobble * motionScale) * dtSeconds;
    node.position.y += (node.velocity.y + 0.65f * wobble * motionScale) * dtSeconds;
    const float margin = node.layer == NodeLayer::OPERATIONAL ? operational_layout::glowRadius(node.role)+2 : 10;
    node.position.x = clamp(node.position.x, margin, physics_config::kCanvasWidth - margin);
    node.position.y = clamp(node.position.y, margin, physics_config::kCanvasHeight - margin);
    node.energy += (node.baseEnergy - node.energy) * physics_config::kEnergyRecoveryRate * dtSeconds;
    node.energy = clamp(node.energy, 0.0f, 1.0f);
    const float speed = sqrtf(node.velocity.x * node.velocity.x + node.velocity.y * node.velocity.y);
    if (speed > stats_.maximumSpeed) stats_.maximumSpeed = speed;
  }
  ++stats_.completedSteps;
}
