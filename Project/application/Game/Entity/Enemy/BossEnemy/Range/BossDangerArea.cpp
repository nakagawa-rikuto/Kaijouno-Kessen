#include "BossDangerArea.h"
// C++
#include <algorithm>

///-------------------------------------------/// 
/// 場所の設定
///-------------------------------------------///
void BossDangerArea::SetPosition(const Vector3& position) {
	position_ = position;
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
