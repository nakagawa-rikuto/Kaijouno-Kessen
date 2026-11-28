#include "BossDangerArea.h"
#include "Service/Particle.h"
// C++
#include <algorithm>
#include <utility>

namespace {
	constexpr Vector3 kParticleOffset{ 0.0f, 0.05f, 0.0f };
}

BossDangerArea::~BossDangerArea() {
	Hide();
}

BossDangerArea& BossDangerArea::operator=(BossDangerArea&& other) noexcept {
	if (this != &other) {
		Hide();
		position_ = other.position_;
		radius_ = other.radius_;
		particle_ = std::move(other.particle_);
	}
	return *this;
}

void BossDangerArea::Show() {
	if (!particle_.expired() || radius_ <= 0.0f) return;
	// DiveArea の円柱は半径5を基準に作られている。
	const float horizontalScale = radius_ / 5.0f;
	particle_ = Service::Particle::Emit("DiveArea", position_ + kParticleOffset,
		{ horizontalScale, 1.0f, horizontalScale });
}

void BossDangerArea::Hide() {
	if (const auto particle = particle_.lock()) {
		particle->Stop();
	}
	particle_.reset();
}

///-------------------------------------------/// 
/// 場所の設定
///-------------------------------------------///
void BossDangerArea::SetPosition(const Vector3& position) {
	position_ = position;
	if (const auto particle = particle_.lock()) {
		particle->SetEmitterPosition(position_ + kParticleOffset);
	}
}

///-------------------------------------------/// 
/// 半径の設定
///-------------------------------------------///
void BossDangerArea::SetRadius(float radius) {
	radius_ = (std::max)(radius, 0.0f);
}
 
///-------------------------------------------/// 
/// 範囲内に含まれるかどうかの判定
///-------------------------------------------///
bool BossDangerArea::Contains(const Vector3& position) const {
	const float dx = position.x - position_.x;
	const float dz = position.z - position_.z;
	return dx * dx + dz * dz <= radius_ * radius_;
}
