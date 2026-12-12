///===Include===///
// 対応するヘッダー
#include "BossRotateAttackState.h"
// サービス
#include "Service/Audio.h"
// BossEnemy
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
// GroundOcean
#include <application/Game/Object/GameGround/GroundOcean.h>
// State
#include <application/Game/Entity/Enemy/BossEnemy/State/Move/BossMoveState.h>
// Service
#include "Service/Particle.h"
// C++
#include <algorithm>
// Math
#include <Math/sMath.h>

///-------------------------------------------///
/// ボスを停止させ、回転攻撃の溜めとパーティクルを開始する
///-------------------------------------------///
void BossRotateAttackState::Enter(BossEnemy* enemy) {
	boss_ = enemy;

	// 前の行動で設定された移動速度をリセットする。
	boss_->SetVelocity({ 0.0f, 0.0f, 0.0f });

	// 攻撃開始
	StartAttack();

	// Particleの生成
	Service::Particle::Emit("Boss", boss_->GetTransform().translate);
}

///-------------------------------------------///
/// 回転攻撃を進めてボスの向きと武器位置を反映し、終了後に移動へ戻る
///-------------------------------------------///
void BossRotateAttackState::Update() {
	// 時間の更新
	UpdateTimer();

	// 攻撃の更新
	UpdateAttack();

	// 攻撃中の姿勢をボスに反映する。
	boss_->SetRotate(state_.rotate);

	// 攻撃フェーズに合わせて武器の位置を更新する。
	boss_->GetWeapon().SetTranslate(state_.weaponPosition);

	// 波紋の生成
	if (isAttacking_) {
		boss_->GetGroundOcean()->AddRipple(boss_->GetWeapon().GetWorldTranslate(), 0.5f, 1.0f);
	}

	// 攻撃の終了を確認して移動ステートに戻る。
	if (isFinished_) {
		boss_->ChangeState(std::make_unique<BossMoveState>());
		return;
	}
}

///-------------------------------------------///
/// パーティクルと武器を停止し、回転攻撃のクールダウンを設定する
///-------------------------------------------///
void BossRotateAttackState::Finalize() {
	// Particleの停止
	Service::Particle::StopParticle("Boss");

	// 武器を無効化
	boss_->GetWeapon().SetActive(false);

	// 次に同じ攻撃を使えるまでのクールダウンを設定する。
	boss_->SetRotateAttackCooldown();

	BossState::Finalize();
}

///-------------------------------------------///
/// ボスの開始姿勢を保存し、回転攻撃の溜めを開始する
///-------------------------------------------///
void BossRotateAttackState::StartAttack() {
	if (phase_ != Phase::Idle && phase_ != Phase::Finished) return;

	state_.phaseTimer = 0.0f;
	state_.rotate = boss_->GetTransform().rotate;
	phase_ = Phase::WindUp;
	isFinished_ = false;
}

///-------------------------------------------///
/// 現在フェーズの経過時間を進める
///-------------------------------------------///
void BossRotateAttackState::UpdateTimer() {
	// タイマーの更新
	state_.phaseTimer += boss_->GetDeltaTime();
}

///-------------------------------------------///
/// 溜め・回転攻撃・姿勢の復帰をフェーズごとに進める
///-------------------------------------------///
void BossRotateAttackState::UpdateAttack() {
	// 現在の攻撃フェーズに対応する処理を呼び出す。
	switch (phase_) {
	case BossRotateAttackState::Phase::WindUp:
		UpdateWindUp();
		break;
	case BossRotateAttackState::Phase::Strike:
		UpdateStrike();
		break;
	case BossRotateAttackState::Phase::Recovery:
		UpdateRecovery();
		break;
	}
}

///-------------------------------------------///
/// 溜めの時間が経過したら武器を有効化する
///-------------------------------------------///
void BossRotateAttackState::UpdateWindUp() {
	const auto& component = boss_->GetComponentParameters().rotateAttack;

	// フェーズの経過時間を進行率に変換する。
	const float t = (component.windUpDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.windUpDuration, 1.0f)
		: 1.0f;

	// フェーズ遷移
	if (t >= 1.0f) {
		// Particleの停止
		Service::Particle::StopParticle("Boss");

		// 武器を有効化
		boss_->GetWeapon().SetActive(true);

		// 攻撃フラグを立てる
		isAttacking_ = true;

		// 次のフェーズへ
		state_.phaseTimer = 0.0f;
		Service::Audio::StartSound("BossRotate");
		phase_ = Phase::Strike;
	}
}

///-------------------------------------------///
/// ボスを Y 軸回りに回転させ、武器の位置を更新する
///-------------------------------------------///
void BossRotateAttackState::UpdateStrike() {
	const auto& component = boss_->GetComponentParameters().rotateAttack;

	// フェーズの経過時間を進行率に変換する。
	const float t = (component.strikeDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.strikeDuration, 1.0f)
		: 1.0f;

	// Y軸ひねり
	const Quaternion strikeYaw = Math::RotateY(component.strikeAngle * (Math::Pi() / 180.0f));
	state_.rotate = Multiply(boss_->GetTransform().rotate, strikeYaw);

	// 武器オフセット
	state_.weaponPosition = component.weaponOffset;

	// フェーズ遷移
	if (t >= 1.0f) {
		state_.phaseTimer = 0.0f;
		phase_ = Phase::Recovery;
	}
}

///-------------------------------------------///
/// ボスの回転と武器の位置を攻撃後の姿勢へ補間する
///-------------------------------------------///
void BossRotateAttackState::UpdateRecovery() {
	const auto& component = boss_->GetComponentParameters().rotateAttack;

	// フェーズの経過時間を進行率に変換する。
	const float t = (component.recoveryDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.recoveryDuration, 1.0f)
		: 1.0f;

	// 回転の補間
	const Quaternion strikeEndYaw = Math::RotateY(-component.strikeAngle * (Math::Pi() / 180.0f));
	const Quaternion strikeEndRot = Multiply(boss_->GetTransform().rotate, strikeEndYaw);
	state_.rotate = Math::SLerp(strikeEndRot, boss_->GetTransform().rotate, t);

	// 武器オフセット
	state_.weaponPosition = component.weaponOffset;

	// フェーズ遷移
	if (t >= 1.0f) {
		// 攻撃終了
		isAttacking_ = false;
		phase_ = Phase::Finished;
		isFinished_ = true;
	}
}
