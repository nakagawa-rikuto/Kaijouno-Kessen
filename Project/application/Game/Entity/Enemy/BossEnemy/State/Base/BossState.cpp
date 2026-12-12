///===Include===///
// 対応するヘッダー
#include "BossState.h"
// BossEnemy
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
// Player
#include "application/Game/Entity/Player/Player.h"

///-------------------------------------------///
/// 現在のステートが保持するボスの参照を解除する
///-------------------------------------------///
void BossState::Finalize() {
	boss_ = nullptr;
}

///-------------------------------------------///
/// ボスとプレイヤーのワールド座標間の距離を求める
///-------------------------------------------///
float BossState::CalcDistToPlayer() const {
	const Vector3 diff = boss_->GetPlayer()->GetTransform().translate - boss_->GetTransform().translate;
	return Length(diff);
}
