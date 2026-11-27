#include "BossMissileAttackState.h"
// BossEnemy
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
// MoveState
#include "application/Game/Entity/Enemy/BossEnemy/State/Move/BossMoveState.h"
// Player
#include "application/Game/Entity/Player/Player.h"
#include "Math/sMath.h"
// C++
#include <algorithm>
#include <memory>
#include <random>

///-------------------------------------------/// 
/// 初期化処理
///-------------------------------------------///
void BossMissileAttackState::Enter(BossEnemy* boss) {
	boss_ = boss;
	boss_->SetVelocity({});

	const auto& component = boss_->GetComponentParameters().missileAttack;
	fireDuration_ = (std::max)(component.fireDuration, 0.1f);
	elapsed_ = 0.0;
	shotsFired_ = 0;
	shotAngles_.clear();
	const int count = (std::max)(component.bulletCount, 0);
	if (count > 0) {
		const float fullTurn = 2.0f * Math::Pi();
		const float angleStep = fullTurn / static_cast<float>(count);
		std::mt19937 random{ std::random_device{}() };
		const float startAngle = std::uniform_real_distribution<float>{ 0.0f, fullTurn }(random);
		std::uniform_real_distribution<float> angleFraction(0.1f, 0.9f);
		// 着弾方向を弾ごとに分け、発射順だけをシャッフルする。
		shotAngles_.reserve(static_cast<std::size_t>(count));
		for (int i = 0; i < count; ++i) {
			shotAngles_.push_back(startAngle + angleStep * (static_cast<float>(i) + angleFraction(random)));
		}
		std::shuffle(shotAngles_.begin(), shotAngles_.end(), random);
	}

	boss_->SetMissileAttackCooldown();
	FireDueMissiles();
}

///-------------------------------------------/// 
/// 更新処理
///-------------------------------------------///
void BossMissileAttackState::Update() {
	elapsed_ += boss_->GetDeltaTime();
	FireDueMissiles();

	/// ===Stateの移動=== ///
	if (elapsed_ >= fireDuration_) {
		// BossMoveStateへ遷移
		boss_->ChangeState(std::make_unique<BossMoveState>());
	}
}

void BossMissileAttackState::FireDueMissiles() {
	const double shotsDue = elapsed_ * static_cast<double>(shotAngles_.size()) / fireDuration_;
	while (shotsFired_ < shotAngles_.size() && static_cast<double>(shotsFired_) <= shotsDue) {
		const Player& player = *boss_->GetPlayer();
		Vector3 target = player.GetTransform().translate;
		target.y = player.GetGroundYPos();
		const bool aimNearPlayer = shotsFired_ % 5 == 0;
		boss_->GetBulletManager().SpawnMissile(boss_->GetTransform(), target,
			boss_->GetComponentParameters().missileAttack, shotAngles_[shotsFired_], aimNearPlayer);
		++shotsFired_;
	}
}

///-------------------------------------------/// 
/// 終了処理
///-------------------------------------------///
void BossMissileAttackState::Finalize() {
	BossState::Finalize();
}
