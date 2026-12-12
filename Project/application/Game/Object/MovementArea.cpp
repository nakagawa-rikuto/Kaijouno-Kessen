///===Include===///
// 対応するヘッダー
#include "MovementArea.h"
// サービス
#include "Service/Particle.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>
#include <numbers>

///-------------------------------------------///
/// 四辺の境界パーティクルを停止する
///-------------------------------------------///
MovementArea::~MovementArea() {
	for (auto& side : sides_) {
		if (auto particle = side.particle.lock()) {
			particle->Stop();
		}
	}
}

///-------------------------------------------///
/// 指定した地面の高さに合わせて移動エリアの四辺に境界パーティクルを発生させる
///-------------------------------------------///
void MovementArea::InitializeBoundary(float groundHeight) {
	// エリアの端の座標と、地面から見た境界パーティクルの中心高さを求める。
	const Vector3 minimum = center_ - halfSize_;
	const Vector3 maximum = center_ + halfSize_;
	const float height = groundHeight + kBoundaryBaseOffset_ + kBoundaryHeight_ * 0.5f;
	constexpr float halfPi = std::numbers::pi_v<float> * 0.5f;

	// 辺の長さに合わせて平面を拡大し、X 座標の上下限に置く境界を90度回す。
	for (size_t i = 0; i < 2; ++i) {
		const float z = i == 0 ? minimum.z : maximum.z;
		const float x = i == 0 ? minimum.x : maximum.x;
		sides_[i] = { z, true, Service::Particle::Emit(kBoundaryParticle_,
			{ center_.x, height, z }, { halfSize_.x, kBoundaryHeight_ * 0.5f, 1.0f }, Vector3{}) };
		sides_[i + 2] = { x, false, Service::Particle::Emit(kBoundaryParticle_,
			{ x, height, center_.z }, { halfSize_.z, kBoundaryHeight_ * 0.5f, 1.0f }, Vector3{ 0.0f, halfPi, 0.0f }) };
	}
}

///-------------------------------------------///
/// プレイヤーとの距離に応じて各辺の境界パーティクルの透明度を更新する
///-------------------------------------------///
void MovementArea::UpdateBoundary(const Vector3& playerPosition) {
	for (auto& side : sides_) {
		if (auto particle = side.particle.lock()) {
			// 辺に垂直な距離を求め、近いほど境界の不透明度を上げる。
			const float axis = side.alongX ? playerPosition.z : playerPosition.x;
			const float distance = std::abs(axis - side.coordinate);
			const float proximity = 1.0f - std::clamp(distance / kHighlightDistance_, 0.0f, 1.0f);
			particle->SetParameter(MiiEngine::ParticleParameter::StartColorA,
				std::lerp(kFarAlpha_, kNearAlpha_, proximity));
		}
	}
}

///-------------------------------------------///
/// 位置を移動エリア内に収め、境界から外へ向かう速度成分を止める
///-------------------------------------------///
void MovementArea::Constrain(Vector3& position, Vector3& velocity) const {
	// エリアの最小・最大座標を求め、X・Y・Z 軸を個別に制限する。
	const Vector3 minimum = center_ - halfSize_;
	const Vector3 maximum = center_ + halfSize_;
	ConstrainAxis(minimum.x, maximum.x, position.x, velocity.x);
	ConstrainAxis(minimum.y, maximum.y, position.y, velocity.y);
	ConstrainAxis(minimum.z, maximum.z, position.z, velocity.z);
}

///-------------------------------------------///
/// 指定された軸の位置を上下限に収め、境界から外向きの速度をゼロにする
///-------------------------------------------///
void MovementArea::ConstrainAxis(float minimum, float maximum, float& position, float& velocity) {
	// 位置を軸の範囲内に収め、境界を越える向きの速度だけを止める。
	position = std::clamp(position, minimum, maximum);
	if ((position <= minimum && velocity < 0.0f) ||
		(position >= maximum && velocity > 0.0f)) {
		velocity = 0.0f;
	}
}
