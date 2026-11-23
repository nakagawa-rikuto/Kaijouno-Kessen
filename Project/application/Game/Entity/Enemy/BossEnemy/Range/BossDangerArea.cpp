#include "BossDangerArea.h"
#include "application/Drawing/3d/Object3d.h"
#include "Engine/Graphics/3d/Model/Model.h"
#include <algorithm>

BossDangerArea::BossDangerArea() : object_(std::make_unique<Object3d>()) {
	// 仮モデル名。専用モデル作成後に置き換える。
	object_->Init(std::make_unique<MiiEngine::Model>(), "BossDangerArea", MiiEngine::LightType::None);
	object_->SetColor({ 1.0f, 0.12f, 0.04f, 0.38f });
	SetRadius(radius_);
}

BossDangerArea::~BossDangerArea() = default;

void BossDangerArea::SetPosition(const Vector3& position) {
	position_ = position;
	object_->SetTranslate(position_);
}

void BossDangerArea::SetRadius(float radius) {
	radius_ = (std::max)(radius, 0.0f);
	// 仮の球モデルを薄くして、地面の範囲表示として使う。
	object_->SetScale({ radius_, 0.04f, radius_ });
}

void BossDangerArea::Draw(MiiEngine::BlendMode mode) const {
	object_->Draw(mode);
}

bool BossDangerArea::Contains(const Vector3& position) const {
	const float dx = position.x - position_.x;
	const float dz = position.z - position_.z;
	return dx * dx + dz * dz <= radius_ * radius_;
}
