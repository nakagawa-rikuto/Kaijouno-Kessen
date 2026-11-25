#include "BossMissileAttackState.h"
// BossEnemy
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
// MoveState
#include "application/Game/Entity/Enemy/BossEnemy/State/Move/BossMoveState.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// C++
#include <memory>

///-------------------------------------------/// 
/// 初期化処理
///-------------------------------------------///
void BossMissileAttackState::Enter(BossEnemy* boss) {
	boss_ = boss;
	boss_->SetVelocity({});

	// Playerの位置を取得
	const Player& player = *boss_->GetPlayer();
	Vector3 target = player.GetTransform().translate;
	target.y = player.GetGroundYPos();

	// ミサイルを発射
	boss_->GetBulletManager().SpawnMissiles(boss_->GetTransform(), target, boss_->GetComponentParameters().missileAttack);
	boss_->SetMissileAttackCooldown();
	recoveryTimer_ = 0.4f;
}

///-------------------------------------------/// 
/// 更新処理
///-------------------------------------------///
void BossMissileAttackState::Update() {
	// タイマーを更新
	recoveryTimer_ -= boss_->GetDeltaTime();

	/// ===Stateの移動=== ///
	if (recoveryTimer_ <= 0.0f) {
		// BossMoveStateへ遷移
		boss_->ChangeState(std::make_unique<BossMoveState>());
	}
}

///-------------------------------------------/// 
/// 終了処理
///-------------------------------------------///
void BossMissileAttackState::Finalize() {
	BossState::Finalize();
}
