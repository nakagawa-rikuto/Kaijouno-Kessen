///===Include===///
// 対応するヘッダー
#include "OceanBuoyancy.h"
// 関連ヘッダー
#include "GroundOcean.h"
// 数学
#include "Math/sMath.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>

///-------------------------------------------///
/// 箱の半サイズと水に対する密度を検証し、浮力計算に使う形状を設定する
///-------------------------------------------///
bool OceanBuoyancy::SetShape(const Vector3& halfSize, float relativeDensity) {
	// 半サイズと密度が有限の正数であることを確認し、密度に下限を設ける。
	if (std::isfinite(halfSize.x) && std::isfinite(halfSize.y) && std::isfinite(halfSize.z) &&
		halfSize.x > 0.0f && halfSize.y > 0.0f && halfSize.z > 0.0f &&
		std::isfinite(relativeDensity) && relativeDensity > 0.0f) {
		halfSize_ = halfSize;
		relativeDensity_ = (std::max)(relativeDensity, 0.05f);
		return true;
	}
	return false;
}

///-------------------------------------------///
/// 並進速度を指定値に設定し、角速度をゼロに戻す
///-------------------------------------------///
void OceanBuoyancy::ResetVelocity(const Vector3& linearVelocity) {
	velocity_ = linearVelocity;
	angularVelocity_ = {};
}

///-------------------------------------------///
/// 箱の各点で水面を調べ、浮力と水の抵抗で位置・回転を更新する
///-------------------------------------------///
void OceanBuoyancy::Update(MiiEngine::QuaternionTransform& transform, const GroundOcean& ocean, float deltaTime) {
	if (!std::isfinite(deltaTime) || deltaTime <= 0.0f) return;

	// 長いフレームの影響を抑えるため、計算時間を制限して短い刻みに分ける。
	constexpr float gravity = 9.81f;
	constexpr float maxStep = 1.0f / 120.0f;
	const float duration = (std::min)(deltaTime, 0.10f);
	const int steps = static_cast<int>(std::ceil(duration / maxStep));
	const float step = duration / static_cast<float>(steps);

	// 箱の半サイズから、各軸の回転のしやすさを求める。
	const Vector3 halfSquared = halfSize_ * halfSize_;
	const Vector3 inverseInertia{
		3.0f / (std::max)(halfSquared.y + halfSquared.z, 0.01f),
		3.0f / (std::max)(halfSquared.x + halfSquared.z, 0.01f),
		3.0f / (std::max)(halfSquared.x + halfSquared.y, 0.01f)
	};

	// 箱の中心から水平に離れた4点で、浮力を近似する。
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
			// 各点をワールド座標へ変換し、その位置の水面の高さと流れを取得する。
			const Vector3 arm = Math::RotateVector(column, rotation);
			const Vector3 center = transform.translate + arm;
			const auto water = ocean.SampleSurface({center.x, center.z});
			if (!water) continue;

			// 水面と箱の高低差から、その点が水に浸かっている割合を求める。
			const float surfaceOffset = water->height - center.y;
			const float submerged = std::clamp(
				(surfaceOffset + verticalHalfHeight) / (2.0f * verticalHalfHeight), 0.0f, 1.0f);
			if (submerged == 0.0f) continue;

			// 並進と回転による上下速度から水の抵抗を求め、浮力と合わせて加速度に反映する。
			const float pointSpeed = velocity_.y + Math::Cross(angularVelocity_, arm).y;
			const float lift = columnLift * submerged;
			const float drag = 2.3f * submerged * pointSpeed;
			acceleration.y += lift - drag;

			// 水深に応じて流れの影響を弱め、物体との流速差から水平抵抗を求める。
			const float depth = (std::max)(surfaceOffset - verticalHalfHeight, 0.0f);
			const float flowFade = std::exp(-0.55f * depth);
			const float lateralDrag = 0.45f * submerged;
			acceleration.x += lateralDrag * (water->horizontalVelocity.x * flowFade - velocity_.x);
			acceleration.z += lateralDrag * (water->horizontalVelocity.y * flowFade - velocity_.z);

			// 浮心を重心より上に置き、浮力と上下抵抗が物体を回す力を求める。
			torque += Math::Cross(arm + up * (halfSize_.y * 0.25f), {0.0f, lift, 0.0f});
			torque += Math::Cross(arm, {0.0f, -drag, 0.0f});
			wetFraction += 0.25f * submerged;
		}

		// 加速度で並進速度を更新し、その速度で物体の位置を進める。
		velocity_ += acceleration * step;
		transform.translate += velocity_ * step;

		// トルクを箱のローカル軸に変換し、慣性と水中での減衰を角速度に反映する。
		const Quaternion inverseRotation{-rotation.x, -rotation.y, -rotation.z, rotation.w};
		const Vector3 localTorque = Math::RotateVector(torque, inverseRotation);
		angularVelocity_ += Math::RotateVector(localTorque * inverseInertia, rotation) * step;
		angularVelocity_ *= std::exp(-2.0f * wetFraction * step);

		// 更新した角速度から、この時間刻みでの姿勢変化を求める。
		const float angularSpeed = Length(angularVelocity_);
		if (angularSpeed > 1e-5f) {
			const Quaternion delta = Math::MakeRotateAxisAngle(
				angularVelocity_ * (1.0f / angularSpeed), angularSpeed * step);
			transform.rotate = Normalize(delta * rotation);
		}
	}
}
