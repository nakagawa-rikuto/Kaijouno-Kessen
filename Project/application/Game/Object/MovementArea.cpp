#include "MovementArea.h"
#include "Service/Particle.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
	constexpr char kBoundaryParticle[] = "MovementBoundary";
	constexpr float kBoundaryBaseOffset = 0.15f;
	constexpr float kBoundaryHeight = 14.0f;
	constexpr float kHighlightDistance = 30.0f;
	constexpr float kFarAlpha = 0.24f;
	constexpr float kNearAlpha = 0.82f;

	void ConstrainAxis(float minimum, float maximum, float& position, float& velocity) {
		position = std::clamp(position, minimum, maximum);
		if ((position <= minimum && velocity < 0.0f) ||
			(position >= maximum && velocity > 0.0f)) {
			velocity = 0.0f;
		}
	}
}

MovementArea::~MovementArea() {
	for (auto& side : sides_) {
		if (auto particle = side.particle.lock()) {
			particle->Stop();
		}
	}
}

void MovementArea::InitializeBoundary(float groundHeight) {
	const Vector3 minimum = center_ - halfSize_;
	const Vector3 maximum = center_ + halfSize_;
	const float height = groundHeight + kBoundaryBaseOffset + kBoundaryHeight * 0.5f;
	constexpr float halfPi = std::numbers::pi_v<float> * 0.5f;

	// パーティクルの平面は中心から各軸に1単位ずつ伸びる。
	for (size_t i = 0; i < 2; ++i) {
		const float z = i == 0 ? minimum.z : maximum.z;
		const float x = i == 0 ? minimum.x : maximum.x;
		sides_[i] = { z, true, Service::Particle::Emit(kBoundaryParticle,
			{ center_.x, height, z }, { halfSize_.x, kBoundaryHeight * 0.5f, 1.0f }, Vector3{}) };
		sides_[i + 2] = { x, false, Service::Particle::Emit(kBoundaryParticle,
			{ x, height, center_.z }, { halfSize_.z, kBoundaryHeight * 0.5f, 1.0f }, Vector3{ 0.0f, halfPi, 0.0f }) };
	}
}

void MovementArea::UpdateBoundary(const Vector3& playerPosition) {
	for (auto& side : sides_) {
		if (auto particle = side.particle.lock()) {
			const float axis = side.alongX ? playerPosition.z : playerPosition.x;
			const float distance = std::abs(axis - side.coordinate);
			const float proximity = 1.0f - std::clamp(distance / kHighlightDistance, 0.0f, 1.0f);
			particle->SetParameter(MiiEngine::ParticleParameter::StartColorA, std::lerp(kFarAlpha, kNearAlpha, proximity));
		}
	}
}

void MovementArea::Constrain(Vector3& position, Vector3& velocity) const {
	const Vector3 minimum = center_ - halfSize_;
	const Vector3 maximum = center_ + halfSize_;
	ConstrainAxis(minimum.x, maximum.x, position.x, velocity.x);
	ConstrainAxis(minimum.y, maximum.y, position.y, velocity.y);
	ConstrainAxis(minimum.z, maximum.z, position.z, velocity.z);
}
