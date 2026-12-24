#pragma once

namespace physics_config {
constexpr float kStepSeconds = 1.0f / 30.0f;
constexpr unsigned char kMaxCatchUpSteps = 4;
constexpr float kMaximumInputDeltaSeconds = 0.25f;
constexpr float kFadeInSeconds = 2.1f;
constexpr float kFadeOutSeconds = 2.4f;
constexpr float kTemporaryConnectionFadeInSeconds = 0.8f;
constexpr float kTemporaryConnectionFadeOutSeconds = 1.2f;
constexpr float kOperationalSpringStrength = 0.18f;
constexpr float kOperationalHomeAttraction = 0.55f;
constexpr float kOperationalRepulsionStrength = 24.0f;
constexpr float kOperationalDamping = 2.4f;
constexpr float kSpringStrength = 0.48f;
constexpr float kRepulsionStrength = 4.2f;
constexpr float kRepulsionDistance = 16.0f;
constexpr float kClusterAttraction = 0.10f;
constexpr float kVelocityDamping = 1.35f;
constexpr float kMaximumVelocity = 8.0f;
constexpr float kBoundaryMargin = 20.0f;
constexpr float kBoundaryStrength = 0.72f;
constexpr float kEnergyRecoveryRate = 0.75f;
constexpr float kCanvasWidth = 320.0f;
constexpr float kCanvasHeight = 240.0f;
constexpr unsigned char kMaximumDemoNodes = 29;
constexpr float kDemoOperationMinimumSeconds = 9.0f;
constexpr float kDemoOperationJitterSeconds = 5.0f;
constexpr float kDemoTemporaryConnectionSeconds = 16.0f;
}
