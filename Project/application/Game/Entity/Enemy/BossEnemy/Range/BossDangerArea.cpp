///===Include===///
// 対応するヘッダー
#include "BossDangerArea.h"
// サービス
#include "Service/Particle.h"
// C++
#include <algorithm>
#include <utility>

///-------------------------------------------///
/// 危険範囲の中心を設定し、表示中の予告を移動させる
///-------------------------------------------///
void BossDangerArea::SetPosition(const Vector3& position) {
	position_ = position;

	// 表示中の予告を新しい中心位置へ追従させる。
	if (const auto particle = particle_.lock()) {
		particle->SetEmitterPosition(position_ + kParticleOffset_);
	}
}

///-------------------------------------------///
/// 危険範囲の半径を 0 以上に丸めて設定する
///-------------------------------------------///
void BossDangerArea::SetRadius(float radius) {
	radius_ = (std::max)(radius, 0.0f);
}

///-------------------------------------------///
/// 危険範囲の予告パーティクルを停止する
///-------------------------------------------///
BossDangerArea::~BossDangerArea() {
	Hide();
}

///-------------------------------------------///
/// 現在の予告を停止してから、別の危険範囲を引き継ぐ
///-------------------------------------------///
BossDangerArea& BossDangerArea::operator=(BossDangerArea&& other) noexcept {
	if (this != &other) {
		// 現在の予告を停止してから移動元の設定と参照を引き継ぐ。
		Hide();
		position_ = other.position_;
		radius_ = other.radius_;
		particle_ = std::move(other.particle_);
	}
	return *this;
}

///-------------------------------------------///
/// 半径に合った大きさで危険範囲の予告を表示する
///-------------------------------------------///
void BossDangerArea::Show() {
	if (!particle_.expired() || radius_ <= 0.0f) return;

	// DiveArea の円柱は半径5を基準に作られている。
	const float horizontalScale = radius_ / 5.0f;
	particle_ = Service::Particle::Emit("DiveArea", position_ + kParticleOffset_,
		{ horizontalScale, 1.0f, horizontalScale });
}

///-------------------------------------------///
/// 予告パーティクルを停止して参照を解除する
///-------------------------------------------///
void BossDangerArea::Hide() {
	if (const auto particle = particle_.lock()) {
		particle->Stop();
	}
	particle_.reset();
}

///-------------------------------------------///
/// 指定位置が危険範囲の XZ 平面上の円内にあるか判定する
///-------------------------------------------///
bool BossDangerArea::Contains(const Vector3& position) const {
	const float dx = position.x - position_.x;
	const float dz = position.z - position_.z;
	return dx * dx + dz * dz <= radius_ * radius_;
}
