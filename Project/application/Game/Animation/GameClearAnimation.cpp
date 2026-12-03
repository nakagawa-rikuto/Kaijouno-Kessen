#include "GameClearAnimation.h"
#include "application/Game/Entity/Player/Player.h"
#include "Engine/Camera/FollowCamera.h"
#include "Math/EasingMath.h"
#include "Math/sMath.h"
#include "Service/DeltaTime.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
	constexpr float kFullTurn = 2.0f * std::numbers::pi_v<float>;
	constexpr float kSecondsPerTurn = 3.0f;
	constexpr float kFrontHoldSeconds = 0.75f;
	constexpr float kLookBlendSeconds = 0.5f;
	constexpr float kFocusHeight = 1.25f;
	constexpr float kCameraRadius = 16.0f;
	constexpr float kCameraHeight = 1.5f;
	constexpr float kMinCameraHeight = 0.5f;
}

void GameClearAnimation::Initialize(const Player& player, MiiEngine::FollowCamera& camera) {
	camera_ = &camera;
	camera_->SetFollowEnabled(false);
	camera_->StopShake();

	const auto playerTransform = player.GetTransform();
	focus_ = playerTransform.translate + Vector3{ 0.0f, kFocusHeight, 0.0f };
	frontAngle_ = Math::GetYAngle(playerTransform.rotate);
	startRotation_ = camera_->GetRotate();

	const Vector3 offset = camera_->GetTranslate() - focus_;
	startRadius_ = std::hypot(offset.x, offset.z);
	startHeight_ = offset.y;
	startAngle_ = startRadius_ > 0.001f ? std::atan2(offset.x, offset.z) : frontAngle_;

	// 現在の視点から正面までの最短角に一周分を加え、動きを途中で止めずに正面へ戻る。
	const float angleToFront = std::remainder(frontAngle_ - startAngle_, kFullTurn);
	sweepAngle_ = angleToFront + std::copysign(kFullTurn, angleToFront);
	orbitDuration_ = kSecondsPerTurn * std::abs(sweepAngle_) / kFullTurn;
	elapsed_ = 0.0f;
}

void GameClearAnimation::Update() {
	elapsed_ += Service::DeltaTime::GetDeltaTime();
	const float progress = std::clamp(elapsed_ / orbitDuration_, 0.0f, 1.0f);
	const float eased = Easing::EaseInOutSine(progress);
	const float angle = progress < 1.0f ? startAngle_ + sweepAngle_ * eased : frontAngle_;
	const float radius = std::lerp(startRadius_, kCameraRadius, eased);
	const float height = std::lerp(startHeight_, kCameraHeight, eased);
	Vector3 position = focus_ + Vector3{ std::sin(angle) * radius, height, std::cos(angle) * radius };
	position.y = (std::max)(position.y, kMinCameraHeight);

	const Vector3 lookDirection = focus_ - position;
	const float horizontalDistance = std::hypot(lookDirection.x, lookDirection.z);
	const float yaw = angle + std::numbers::pi_v<float>;
	const float pitch = -std::atan2(lookDirection.y, horizontalDistance);
	const Quaternion lookRotation = Math::RotateY(yaw) * Math::RotateX(pitch);
	const float lookBlend = Easing::EaseInOutSine(std::clamp(elapsed_ / kLookBlendSeconds, 0.0f, 1.0f));
	camera_->SetTranslate(position);
	camera_->SetRotate(Math::SLerp(startRotation_, lookRotation, lookBlend));
}

bool GameClearAnimation::IsCompleted() const {
	return elapsed_ >= orbitDuration_ + kFrontHoldSeconds;
}
