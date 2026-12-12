///===Include===///
// 対応するヘッダー
#include "BossMissileAttackState.h"
// サービス
#include "Service/Audio.h"
// BossEnemy
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
// MoveState
#include "application/Game/Entity/Enemy/BossEnemy/State/Move/BossMoveState.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// 数学
#include "Math/sMath.h"
// C++
#include <algorithm>
#include <memory>
#include <random>

///-------------------------------------------///
/// ミサイルの着弾方向と発射順を決め、初回の発射とクールダウンを開始する
///-------------------------------------------///
void BossMissileAttackState::Enter(BossEnemy* boss) {
	boss_ = boss;
	boss_->SetVelocity({});

	// 発射時間と今回の発射数を設定する。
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

	// クールダウンを開始し、現時刻に発射予定の弾を出す。
	boss_->SetMissileAttackCooldown();
	FireDueMissiles();
}

///-------------------------------------------///
/// 経過時刻に応じてミサイルを発射し、発射時間が終わったら移動に戻る
///-------------------------------------------///
void BossMissileAttackState::Update() {
	// 経過時間までに予定していた弾を発射する。
	elapsed_ += boss_->GetDeltaTime();
	FireDueMissiles();

	// Stateの移動
	if (elapsed_ >= fireDuration_) {
		// BossMoveStateへ遷移
		boss_->ChangeState(std::make_unique<BossMoveState>());
	}
}

///-------------------------------------------///
/// 現在時刻までに発射予定のミサイルをプレイヤーの周辺へ向けて発射する
///-------------------------------------------///
void BossMissileAttackState::FireDueMissiles() {
	// 発射時間に対する進捗から発射済みであるべき弾数を求める。
	const double shotsDue = elapsed_ * static_cast<double>(shotAngles_.size()) / fireDuration_;
	while (shotsFired_ < shotAngles_.size() && static_cast<double>(shotsFired_) <= shotsDue) {
		// プレイヤー足元を基準にし、5 発に 1 発は近くを狙う。
		const Player& player = *boss_->GetPlayer();
		Vector3 target = player.GetTransform().translate;
		target.y = player.GetGroundYPos();
		const bool aimNearPlayer = shotsFired_ % 5 == 0;
		boss_->GetBulletManager().SpawnMissile(boss_->GetTransform(), target,
			boss_->GetComponentParameters().missileAttack, shotAngles_[shotsFired_], aimNearPlayer);
		Service::Audio::StartSound("BossMissileLaunch");
		++shotsFired_;
	}
}

///-------------------------------------------///
/// ミサイル発射ステートが保持するボスの参照を解除する
///-------------------------------------------///
void BossMissileAttackState::Finalize() {
	BossState::Finalize();
}
