///===Include===///
// 対応するヘッダー
#include "BossTeleportState.h"
// Boss
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// Service
#include <Service/Particle.h>
// State
#include <application/Game/Entity/Enemy/BossEnemy/State/Attack/Close/BossJumpSmashAttackState.h>
// Math
#include <Math/sMath.h>

///-------------------------------------------///
/// 現在位置を基準に、指定距離の範囲内から移動先を抽選する
///-------------------------------------------///
Vector3 BossTeleportState::SetNextPosition(float minRange, float maxRange, const Vector3& currentPosition) {
	// 計算
	if (minRange > maxRange) {
		std::swap(minRange, maxRange);
	}

	// ランダムな角度と距離を生成
	std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * Math::Pi());
	std::uniform_real_distribution<float> distanceDist(minRange, maxRange);

	// ランダムな値の設定
	float angle = angleDist(randomEngine_);
	float distance = distanceDist(randomEngine_);

	// 移動先の設定
	return Vector3{
		std::cos(angle) * distance,
		currentPosition.y,
		std::sin(angle) * distance
	};
}

///-------------------------------------------///
/// テレポートの距離範囲を保存し、行き先抽選用の乱数を初期化する
///-------------------------------------------///
BossTeleportState::BossTeleportState(const float minRange, const float maxRange) {
	minRange_ = minRange;
	maxRange_ = maxRange;

	// ランダムエンジンの初期化
	std::seed_seq seed{
		static_cast<uint32_t>(std::time(nullptr)),
		static_cast<uint32_t>(reinterpret_cast<uintptr_t>(this)),
	};
	randomEngine_.seed(seed);
}

///-------------------------------------------///
/// テレポートの設定を取得し、演出中の当たり判定を無効にする
///-------------------------------------------///
void BossTeleportState::Enter(BossEnemy* enemy) {
	boss_ = enemy;
	state_.teleportCount = 0; // テレポート回数の初期化
	boss_->SetVelocity({ 0.0f, 0.0f, 0.0f });

	// テレポート開始
	StartTeleport();

	// Bossの当たり判定を一時的に無効化
	boss_->SetColliderActive(false);
}

///-------------------------------------------///
/// 移動・回転・透明度をボスに反映し、演出終了後の行動を決める
///-------------------------------------------///
void BossTeleportState::Update() {
	if (!boss_) return;

	// テレポートの更新
	UpdateTeleport();

	// 移動ベクトルの適用
	boss_->SetVelocity(state_.velocity);

	// 攻撃中の姿勢をボスに反映する。
	boss_->SetRotate(state_.rotate);

	// 透明度の反映
	Vector4 currentColor = boss_->GetColor();
	boss_->SetColor({ currentColor.x, currentColor.y, currentColor.z, state_.colorAlpha });

	// Stateの変更
	if (isFinished_) {
		state_.teleportCount++;

		if (state_.teleportCount < kMaxTeleportCount_) {
			// テレポートを繰り返す
			boss_->SetVelocity({ 0.0f, 0.0f, 0.0f });
			StartTeleport();
		} else {
			// Stateを変更
			boss_->ChangeState(std::make_unique<BossJumpSmashAttackState>());
		}
	}
}

///-------------------------------------------///
/// ボスのコライダーを再登録してテレポートを終了する
///-------------------------------------------///
void BossTeleportState::Finalize() {
	// Colliderを再度有効化
	boss_->SetColliderActive(true);
	BossState::Finalize();
}

///-------------------------------------------///
/// フェーズと演出の値を初期化し、移動先を決める
///-------------------------------------------///
void BossTeleportState::StartTeleport() {
	// 状態のリセット
	phase_ = Phase::SpinOut;
	state_.phaseTimer = 0.0f;
	state_.colorAlpha = 1.0f;
	startRotation_ = boss_->GetTransform().rotate;
	state_.rotate = startRotation_;
	startPosition_ = boss_->GetTransform().translate;
	isFinished_ = false;

	// ワープ先の決定
	Vector3 offset = SetNextPosition(minRange_, maxRange_, startPosition_);
	nextPosition_ = offset + boss_->GetPlayer()->GetTransform().translate; // 現在位置からのオフセットとして計算
	nextPosition_.y = state_.rotate.y; // Y座標は変えない
}

///-------------------------------------------///
/// 消失・移動・出現の各フェーズを進める
///-------------------------------------------///
void BossTeleportState::UpdateTeleport() {
	if (phase_ == Phase::None) return;

	// フェーズごとの演出
	switch (phase_) {
	case BossTeleportState::Phase::SpinOut:
		UpdateSpinOut();
		break;
	case BossTeleportState::Phase::Warp:
		UpdateWarp();
		break;
	case BossTeleportState::Phase::SpinIn:
		UpdateSpinIn();
		break;
	}
}

///-------------------------------------------///
/// 現在地でボスを回転させながら透明にする
///-------------------------------------------///
void BossTeleportState::UpdateSpinOut() {
	const float duration = boss_->GetComponentParameters().teleport.spinOutDuration;
	float t = (duration > 0.0f) ? (state_.phaseTimer / duration) : 1.0f;
	t = (std::min)(t, 1.0f);

	// 透明度を線形に下げる（1 → 0）
	state_.colorAlpha= 1.0f - t;

	// t² の EaseIn で 1周（2π）回転（startRotation を基点に乗算）
	const float spinAngle = (t * t) * 2.0f * Math::Pi();
	state_.rotate = Multiply(startRotation_, Math::RotateY(spinAngle));

	// 移動なし
	state_.velocity = { 0.0f, 0.0f, 0.0f };

	// 現在地にパーティクルを出し続ける
	Vector3 particlePosition = boss_->GetTransform().translate - Vector3{ 0.0f, boss_->GetOBB().halfSize.y, 0.0f };
	teleportParticle_ = Service::Particle::Emit("EnemyTeleportParticle", boss_->GetTransform().translate + boss_->GetOBB().halfSize);

	if (t >= 1.0f) {
		// 完全に透明になったら Warp フェーズへ
		startRotation_ = state_.rotate;
		phase_ = Phase::Warp;
		state_.phaseTimer = 0.0f;
	}
}

///-------------------------------------------///
/// 透明な状態のまま、決めた移動先へボスを移動させる
///-------------------------------------------///
void BossTeleportState::UpdateWarp() {
	const float duration = boss_->GetComponentParameters().teleport.warpDuration;

	// 完全に透明のまま
	state_.colorAlpha = 0.0f;

	// warpStartPosition → nextPosition を warpDuration 秒で均等に移動
	const float remaining = duration - (std::min)(state_.phaseTimer, duration);
	if (remaining > 0.0f) {
		Vector3 fullDistance = nextPosition_ - startPosition_;
		fullDistance.y = 0.0f;
		state_.velocity = fullDistance / duration;
	} else {
		state_.velocity = { 0.0f, 0.0f, 0.0f };

		// NextPosition に到達したら SpinIn へ
		startRotation_ = state_.rotate;
		phase_ = Phase::SpinIn;
		state_.phaseTimer = 0.0f;
	}
}

///-------------------------------------------///
/// 移動先でボスを回転させながら再表示する
///-------------------------------------------///
void BossTeleportState::UpdateSpinIn() {
	const float duration = boss_->GetComponentParameters().teleport.spinInDuration;
	float t = (duration > 0.0f) ? (state_.phaseTimer / duration) : 1.0f;
	t = (std::min)(t, 1.0f);

	// 透明度を線形に上げる（0 → 1）
	state_.colorAlpha = t;

	// √t の EaseOut で 1周（2π）回転（startRotation を基点に乗算）
	const float spinAngle = std::sqrt(t) * 2.0f * Math::Pi();
	state_.rotate = Multiply(startRotation_, Math::RotateY(spinAngle));

	// 移動なし
	state_.velocity = { 0.0f, 0.0f, 0.0f };

	// 現在地にパーティクル出し続ける
	Vector3 particlePosition = boss_->GetTransform().translate - Vector3{ 0.0f, boss_->GetOBB().halfSize.y, 0.0f };
	teleportParticle_ = Service::Particle::Emit("EnemyTeleportParticle", boss_->GetTransform().translate + boss_->GetOBB().halfSize);

	if (t >= 1.0f) {
		// 演出完了
		isFinished_ = true;
		phase_ = Phase::None;
	}
}
