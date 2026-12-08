#include "OceanBuoyancy.h"
#include "GroundOcean.h"
#include "Math/sMath.h"
#include <algorithm>
#include <cmath>

bool OceanBuoyancy::SetShape(const Vector3& halfSize, float relativeDensity) {
	if (std::isfinite(halfSize.x) && std::isfinite(halfSize.y) && std::isfinite(halfSize.z) &&
		halfSize.x > 0.0f && halfSize.y > 0.0f && halfSize.z > 0.0f &&
		std::isfinite(relativeDensity) && relativeDensity > 0.0f) {
		halfSize_ = halfSize;
		relativeDensity_ = (std::max)(relativeDensity, 0.05f);
		return true;
	}
	return false;
}

void OceanBuoyancy::ResetVelocity(const Vector3& linearVelocity) {
	velocity_ = linearVelocity;
	angularVelocity_ = {};
}

void OceanBuoyancy::Update(MiiEngine::QuaternionTransform& transform, const GroundOcean& ocean, float deltaTime) {
	if (!std::isfinite(deltaTime) || deltaTime <= 0.0f) return;

	constexpr float gravity = 9.81f;
	constexpr float maxStep = 1.0f / 120.0f;
	const float duration = (std::min)(deltaTime, 0.10f);
	const int steps = static_cast<int>(std::ceil(duration / maxStep));
	const float step = duration / static_cast<float>(steps);
	const Vector3 halfSquared = halfSize_ * halfSize_;
	const Vector3 inverseInertia{
		3.0f / (std::max)(halfSquared.y + halfSquared.z, 0.01f),
		3.0f / (std::max)(halfSquared.x + halfSquared.z, 0.01f),
		3.0f / (std::max)(halfSquared.x + halfSquared.y, 0.01f)
	};
	const Vector3 columns[] = {
		{-halfSize_.x * 0.7f, 0.0f, -halfSize_.z * 0.7f},
		{ halfSize_.x * 0.7f, 0.0f, -halfSize_.z * 0.7f},
		{-halfSize_.x * 0.7f, 0.0f,  halfSize_.z * 0.7f},
		{ halfSize_.x * 0.7f, 0.0f,  halfSize_.z * 0.7f}
	};
	const float columnLift = gravity / (4.0f * relativeDensity_);

	for (int i = 0; i < steps; ++i) {
		const Quaternion& rotation = transform.rotate;
		const Vector3 up = Math::RotateVector({0.0f, 1.0f, 0.0f}, rotation);
		const float verticalHalfHeight = (std::max)(std::abs(up.y) * halfSize_.y, halfSize_.y * 0.25f);
		Vector3 acceleration{0.0f, -gravity, 0.0f};
		Vector3 torque{};
		float wetFraction = 0.0f;

		for (const Vector3& column : columns) {
			const Vector3 arm = Math::RotateVector(column, rotation);
			const Vector3 center = transform.translate + arm;
			const auto water = ocean.SampleSurface({center.x, center.z});
			if (!water) continue;

			const float surfaceOffset = water->height - center.y;
			const float submerged = std::clamp((surfaceOffset + verticalHalfHeight) / (2.0f * verticalHalfHeight), 0.0f, 1.0f);
			if (submerged == 0.0f) continue;
			const float pointSpeed = velocity_.y + Math::Cross(angularVelocity_, arm).y;
			const float lift = columnLift * submerged;
			const float drag = 2.3f * submerged * pointSpeed;
			acceleration.y += lift - drag;
			// 物体と水の流速差に応じて水平抵抗を加える。
			const float depth = (std::max)(surfaceOffset - verticalHalfHeight, 0.0f);
			const float flowFade = std::exp(-0.55f * depth);
			const float lateralDrag = 0.45f * submerged;
			acceleration.x += lateralDrag * (water->horizontalVelocity.x * flowFade - velocity_.x);
			acceleration.z += lateralDrag * (water->horizontalVelocity.y * flowFade - velocity_.z);
			// 浮心を重心より上に置き、沈んだ箱が反転したままになりにくくする。
			torque += Math::Cross(arm + up * (halfSize_.y * 0.25f), {0.0f, lift, 0.0f});
			torque += Math::Cross(arm, {0.0f, -drag, 0.0f});
			wetFraction += 0.25f * submerged;
		}

		velocity_ += acceleration * step;
		transform.translate += velocity_ * step;

		const Quaternion inverseRotation{-rotation.x, -rotation.y, -rotation.z, rotation.w};
		const Vector3 localTorque = Math::RotateVector(torque, inverseRotation);
		angularVelocity_ += Math::RotateVector(localTorque * inverseInertia, rotation) * step;
		angularVelocity_ *= std::exp(-2.0f * wetFraction * step);
		const float angularSpeed = Length(angularVelocity_);
		if (angularSpeed > 1e-5f) {
			const Quaternion delta = Math::MakeRotateAxisAngle(angularVelocity_ * (1.0f / angularSpeed), angularSpeed * step);
			transform.rotate = Normalize(delta * rotation);
		}
	}
}
