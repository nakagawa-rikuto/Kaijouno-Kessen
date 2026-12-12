///===Include===///
// 対応するヘッダー
#include "BossDownwarAttackState.h"
// サービス
#include "Service/Audio.h"
// BossEnemy
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
// GroundOcean
#include <application/Game/Object/GameGround/GroundOcean.h>
// State
#include <application/Game/Entity/Enemy/BossEnemy/State/Move/BossMoveState.h>
// C++
#include <algorithm>
// Math
#include <Math/sMath.h>
#include <Math/EasingMath.h>
#include <Math/MatrixMath.h>

///-------------------------------------------///
/// ボスを停止させ、武器を有効にして振り下ろしを開始する
///-------------------------------------------///
void BossDownwarAttackState::Enter(BossEnemy* enemy) {
	boss_ = enemy;

	// 前の行動で設定された移動速度をリセットする。
	boss_->SetVelocity({ 0.0f, 0.0f, 0.0f });

	// 攻撃開始
	StartAttack(boss_->GetTransform().rotate);

	// 溜め中は当たり判定を無効にし、振り下ろし開始時に有効化する。
	strikeHitboxActive_ = false;
	boss_->GetWeapon().SetActive(false);
}

///-------------------------------------------///
/// タイマーと攻撃フェーズを進め、移動・回転・武器の位置に反映する
///-------------------------------------------///
void BossDownwarAttackState::Update() {
	// タイマーの更新
	UpdateTimer();

	// 攻撃の更新
	UpdateAttack();

	// 計算した移動速度をボスに反映する。
	boss_->SetVelocity(state_.velocity);

	// 攻撃中の姿勢をボスに反映する。
	boss_->SetRotate(state_.rotation);

	// 攻撃フェーズに合わせて武器の位置を更新する。
	boss_->GetWeapon().SetTranslate(state_.weaponPosition);

	// 攻撃の終了を確認して移動ステートに戻る。
	if (isFinished_) {
		boss_->ChangeState(std::make_unique<BossMoveState>());
		return;
	}
}

///-------------------------------------------///
/// 武器を無効化し、振り下ろし攻撃のクールダウンを設定する
///-------------------------------------------///
void BossDownwarAttackState::Finalize() {
	// 次に同じ攻撃を使えるまでのクールダウンを設定する。
	boss_->SetDownwardSwingAttackCooldown();

	// 武器を無効化
	boss_->GetWeapon().SetActive(false);

	BossState::Finalize();
}

///-------------------------------------------///
/// 開始時のボスの回転を保存し、振り下ろしの溜めに入る
///-------------------------------------------///
void BossDownwarAttackState::StartAttack(const Quaternion& rotate) {
	// フェーズがIdleかFinished以外のときは開始できない
	if (phase_ != Phase::Idle && phase_ != Phase::Finished) return;

	state_.phaseTimer = 0.0f;
	startRotation = rotate;
	phase_ = Phase::WindUp;
	isFinished_ = false;
}

///-------------------------------------------///
/// 現在フェーズの経過時間を進める
///-------------------------------------------///
void BossDownwarAttackState::UpdateTimer() {
	// タイマーの更新
	state_.phaseTimer += boss_->GetDeltaTime();
}

///-------------------------------------------///
/// 溜め・振り下ろし・姿勢の維持・復帰をフェーズごとに進める
///-------------------------------------------///
void BossDownwarAttackState::UpdateAttack() {
	// 現在の攻撃フェーズに対応する処理を呼び出す。
	switch (phase_) {
	case BossDownwarAttackState::Phase::WindUp:
		UpdateWindUp();
		break;
	case BossDownwarAttackState::Phase::Strike:
		UpdateStrike();
		break;
	case BossDownwarAttackState::Phase::HoldDown:
		UpdateHoldDown();
		break;
	case BossDownwarAttackState::Phase::Recovery:
		UpdateRecovery();
		break;
	}
}

///-------------------------------------------///
/// ボスと武器を振り下ろし前の溜め姿勢へ補間する
///-------------------------------------------///
void BossDownwarAttackState::UpdateWindUp() {
	const auto& component = boss_->GetComponentParameters().downwardSwingAttack;

	// フェーズの経過時間を進行率に変換する。
	const float rawT = (component.windUpDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.windUpDuration, 1.0f)
		: 1.0f;
	const float t = Easing::EaseOutQuad(rawT);

	// 回転の補間
	const float currentAngle = Math::Lerp(0.0f, component.windUpPitch, t);
	const Quaternion crouchRot = Math::RotateX(currentAngle * Math::Pi() / 180.0f);
	state_.rotation = Multiply(startRotation, crouchRot);
	boss_->SetRotate(state_.rotation);

	// 現在の姿勢に合わせて武器のオフセットを設定する。
	state_.weaponPosition = component.weaponOffset;
	boss_->GetWeapon().SetTranslate(state_.weaponPosition);

	// 移動なし
	state_.velocity = { 0.0f, 0.0f, 0.0f };
	boss_->SetVelocity(state_.velocity);

	// フェーズ遷移
	if (rawT >= 1.0f) {
		// タイマーをリセット
		state_.phaseTimer = 0.0f;

		// ストライクへ遷移
		Service::Audio::StartSound("BossDownward");
		phase_ = Phase::Strike;
	}
}

///-------------------------------------------///
/// 武器を振り下ろしながら踏み込み、水しぶきと次のフェーズを処理する
///-------------------------------------------///
void BossDownwarAttackState::UpdateStrike() {
	const auto& component = boss_->GetComponentParameters().downwardSwingAttack;
	if (!strikeHitboxActive_) {
		boss_->GetWeapon().SetActive(true);
		strikeHitboxActive_ = true;
	}

	// フェーズの経過時間を進行率に変換する。
	const float rawT = (component.strikeDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.strikeDuration, 1.0f)
		: 1.0f;
	const float t = Easing::EaseInQuad(rawT);

	// 回転の補間
	const float startAngle = component.windUpPitch;
	const float endAngle = component.strikeForwardPitch;
	const float currentAngle = startAngle + (endAngle - startAngle) * t;
	const Quaternion strikePitch = Math::RotateX(currentAngle * Math::Pi() / 180.0f);
	state_.rotation = Multiply(boss_->GetTransform().rotate, strikePitch);

	// 現在の姿勢に合わせて武器のオフセットを設定する。
	state_.weaponPosition = component.weaponOffset;

	// 踏み込み
	const float prevRawT = (std::max)(0.0f, (state_.phaseTimer - boss_->GetDeltaTime()) / component.strikeDuration);
	const float prevT = Easing::EaseInQuad((std::min)(prevRawT, 1.0f));
	const float stepTotal = component.strikeStepForward * t;
	const float prevStepTotal = component.strikeStepForward * prevT;
	const float deltaStep = stepTotal - prevStepTotal;

	// baseRotation でローカル前方をワールド空間へ変換
	const Vector3 localForward = { 0.0f, 0.0f, 1.0f };
	const Vector3 worldForward = Math::RotateVector(localForward, boss_->GetTransform().rotate);

	// 前方単位ベクトル × 今フレームの移動量
	state_.velocity = Vector3{
		worldForward.x * deltaStep / boss_->GetDeltaTime(),
		worldForward.y * deltaStep / boss_->GetDeltaTime(),
		worldForward.z * deltaStep / boss_->GetDeltaTime()
	};

	// フェーズ遷移
	if (rawT >= 1.0f) {
		boss_->GetWeapon().SetActive(false);
		strikeHitboxActive_ = false;
		const auto& bossTransform = boss_->GetTransform();
		const auto strikeWorld = Math::MakeAffineQuaternionMatrix(bossTransform.scale, state_.rotation,bossTransform.translate + state_.velocity);
		const Vector3 impactPosition = Math::TransformCoordinates(state_.weaponPosition, strikeWorld);
		constexpr float kImpactRadius = 3.0f;
		constexpr float kImpactStrength = 1.5f;
		boss_->GetGroundOcean()->AddImpactSplash(impactPosition, kImpactRadius, kImpactStrength);

		// タイマーをリセット
		state_.phaseTimer = 0.0f;

		// ホールドダウンの有無で遷移先を変える
		if (component.holdDownDuration > 0.0f) {
			phase_ = Phase::HoldDown;
		} else {
			phase_ = Phase::Recovery;
		}
	}
}

///-------------------------------------------///
/// 振り下ろし後の姿勢を適用し、復帰へ進む
///-------------------------------------------///
void BossDownwarAttackState::UpdateHoldDown() {
	const auto& component = boss_->GetComponentParameters().downwardSwingAttack;

	// ホールドダウンの終了条件を評価する。
	const float t = (component.holdDownDuration > 0.0f)
		? (state_.phaseTimer / component.holdDownDuration, 1.0f)
		: 1.0f;

	// 振り下ろし終了時の姿勢を反映する。
	const Quaternion holdPitch = Math::RotateX(-component.strikeForwardPitch * Math::Pi() / 180.0f);
	state_.rotation = Multiply(boss_->GetTransform().rotate, holdPitch);

	// 現在の姿勢に合わせて武器のオフセットを設定する。
	state_.weaponPosition = component.weaponOffset;

	// 移動は止まる
	state_.velocity = Vector3{ 0.0f, 0.0f, 0.0f }; // 踏み込みは止まる

	// フェーズ遷移
	if (t >= 1.0f) {
		// タイマーリセット
		state_.phaseTimer = 0.0f;

		// リカバリーへ遷移
		phase_ = Phase::Recovery;
	}
}

///-------------------------------------------///
/// ボスと武器を通常の姿勢へ戻して攻撃を終える
///-------------------------------------------///
void BossDownwarAttackState::UpdateRecovery() {
	const auto& component = boss_->GetComponentParameters().downwardSwingAttack;

	// フェーズの経過時間を進行率に変換する。
	const float t = (component.recoveryDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.recoveryDuration, 1.0f)
		: 1.0f;

	// 回転の補間
	const Quaternion strikeEndRot = Multiply(boss_->GetTransform().rotate, Math::RotateX(-component.strikeForwardPitch * Math::Pi() / 180.0f));
	state_.rotation = Math::SLerp(strikeEndRot, startRotation, t);

	// 現在の姿勢に合わせて武器のオフセットを設定する。
	state_.weaponPosition = component.weaponOffset;

	// Recovery中は移動しない
	state_.velocity = Vector3{ 0.0f, 0.0f, 0.0f };

	// フェーズ遷移
	if (t >= 1.0f) {
		phase_ = Phase::Finished;
		isFinished_ = true;
	}
}
