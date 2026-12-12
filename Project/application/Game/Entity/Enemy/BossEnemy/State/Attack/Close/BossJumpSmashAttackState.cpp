///===Include===///
// 対応するヘッダー
#include "BossJumpSmashAttackState.h"
// サービス
#include "Service/Audio.h"
// BossEnemy
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// GroundOcean
#include <application/Game/Object/GameGround/GroundOcean.h>
// State
#include <application/Game/Entity/Enemy/BossEnemy/State/Move/BossMoveState.h>// C++
// C++
#include <algorithm>
// Math
#include <Math/sMath.h>
#include <Math/EasingMath.h>

///-------------------------------------------///
/// 距離に応じた目標位置を設定し、武器を有効にして攻撃を開始する
///-------------------------------------------///
void BossJumpSmashAttackState::Enter(BossEnemy* enemy) {
	boss_ = enemy;

	// 前の行動で設定された移動速度をリセットする。
	boss_->SetVelocity({ 0.0f, 0.0f, 0.0f });

	// 攻撃開始
	const float dist = CalcDistToPlayer();
	StartAttack(dist);

	// 武器を有効化
	boss_->GetWeapon().SetActive(true);
}

///-------------------------------------------///
/// 跳躍と着地のフェーズを進め、速度・姿勢・武器位置を反映する
///-------------------------------------------///
void BossJumpSmashAttackState::Update() {
	// 毎フレーム速度をリセット
	state_.velocity = { 0.0f, 0.0f, 0.0f };

	// 非アクティブフェーズ
	if (phase_ == Phase::Idle || phase_ == Phase::Finished) {
		state_.rotation = startRotation_;
		state_.weaponPosition = boss_->GetComponentParameters().jumpSmashAttack.weaponOffset;
		isFinished_ = (phase_ == Phase::Finished);
	} else {
		// タイマーの更新
		state_.phaseTimer += boss_->GetDeltaTime();

		// 攻撃の更新
		UpdateAttack();
	}

	// 計算した移動速度をボスに反映する。
	boss_->SetVelocity(state_.velocity);

	// 攻撃中の姿勢をボスに反映する。
	boss_->SetRotate(state_.rotation);

	// 攻撃フェーズに合わせて武器の位置を更新する。
	boss_->GetWeapon().SetTranslate(state_.weaponPosition);

	// 攻撃終了の判定
	if (isFinished_) {
		//  BossMoveStateへ遷移
		boss_->ChangeState(std::make_unique<BossMoveState>());
		return;
	}
}

///-------------------------------------------///
/// 武器を無効化し、ジャンプ叩きつけのクールダウンを設定する
///-------------------------------------------///
void BossJumpSmashAttackState::Finalize() {
	// 次に同じ攻撃を使えるまでのクールダウンを設定する。
	boss_->SetJumpSmashAttackCooldown();

	// 武器を無効化
	boss_->GetWeapon().SetActive(false);

	BossState::Finalize();
}

///-------------------------------------------///
/// 現在位置と向き、距離から跳躍を始める位置と着地位置を設定する
///-------------------------------------------///
void BossJumpSmashAttackState::StartAttack(float distance) {
	// すでにアクティブな場合は無視
	if (phase_ != Phase::Idle && phase_ != Phase::Finished) return;

	// 攻撃開始に必要な情報を state_ に保存
	state_.phaseTimer = 0.0f;
	const auto& component = boss_->GetComponentParameters().jumpSmashAttack;
	state_.distance = std::clamp(
		distance,
		component.minDistance,
		component.maxDistance);
	state_.position = boss_->GetTransform().translate;

	startPosition_ = boss_->GetTransform().translate;
	targetPosition_ = boss_->GetPlayer()->GetTransform().translate;
	startRotation_ = boss_->GetTransform().rotate;

	phase_ = Phase::LeapWindUp;
}

///-------------------------------------------///
/// 溜め・跳躍・叩きつけ・姿勢の復帰をフェーズごとに進める
///-------------------------------------------///
void BossJumpSmashAttackState::UpdateAttack() {
	// 現在の攻撃フェーズに対応する処理を呼び出す。
	switch (phase_) {
	case Phase::LeapWindUp:
		UpdateLeapWindUp();
		break;
	case Phase::Leap:
		UpdateLeap();
		break;
	case Phase::Strike:
		UpdateStrike();
		break;
	case Phase::HoldDown:
		UpdateHoldDown();
		break;
	case Phase::Recovery:
		UpdateRecovery();
		break;
	default: break;
	}
}

///-------------------------------------------///
/// 跳躍前にかがむ姿勢へ補間し、離陸時に波紋を発生させる
///-------------------------------------------///
void BossJumpSmashAttackState::UpdateLeapWindUp() {
	const auto& component = boss_->GetComponentParameters().jumpSmashAttack;

	// フェーズの経過時間を進行率に変換する。
	const float rawT = (component.leapWindUpDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.leapWindUpDuration, 1.0f)
		: 1.0f;
	const float t = Easing::EaseOutQuad(rawT);

	// 回転の補間
	const float crouchAngle = Math::Lerp(0.0f, component.leapWindUpCrouchPitch, t);
	const Quaternion crouchRot = Math::RotateX(crouchAngle * (Math::Pi() / 180.0f));
	state_.rotation = Multiply(startRotation_, crouchRot);

	// 現在の姿勢に合わせて武器のオフセットを設定する。
	state_.weaponPosition = component.weaponOffset;

	// 移動なし
	state_.velocity = {};

	// フェーズ遷移
	if (rawT >= 1.0f) {
		// 波紋を生成
		boss_->GetGroundOcean()->AddRipple(boss_->GetTransform().translate, 1.0f, 0.1f);

		// 次のフェーズへ
		state_.phaseTimer = 0.0f;
		phase_ = Phase::Leap;
	}
}

///-------------------------------------------///
/// 放物線に沿って着地点へ移動し、上昇と降下に応じて姿勢を更新する
///-------------------------------------------///
void BossJumpSmashAttackState::UpdateLeap() {
	const auto& component = boss_->GetComponentParameters().jumpSmashAttack;

	// フェーズの経過時間を進行率に変換する。
	float ration = state_.distance / component.maxDistance;
	float actualDuration = component.leapDuration * ration;
	const float t = (actualDuration > 0.0f) ? (std::min)(state_.phaseTimer / actualDuration, 1.0f) : 1.0f;

	// 位置計算
	// 水平
	const Vector3 horizontalPos = Math::Lerp(startPosition_, targetPosition_, t);

	// 垂直
	const float arcY = CalcParabolaHeight(t);
	const Vector3 nextPosition = Vector3{
		horizontalPos.x,
		horizontalPos.y + arcY,
		horizontalPos.z
	};

	// velocity
	state_.velocity = nextPosition - state_.position;

	// currentPositionを更新更新
	state_.position = nextPosition;

	// ピッチ計算
	float pitchAngle = 0.0f;
	if (t <= 0.5f) {
		// 上昇フェーズ
		const float ascT = t / 0.5f; // 0.0〜1.0 に正規化
		pitchAngle = component.leapAscentPitch * ascT;
	} else {
		// 降下フェーズ
		const float descT = (t - 0.5f) / 0.5f; // 0.0〜1.0 に正規化
		const float startAngle = component.leapAscentPitch;
		const float endAngle = -component.leapDescentPitch;
		pitchAngle = startAngle + (endAngle - startAngle) * descT;
	}
	const Quaternion leapPitch = Math::RotateX(pitchAngle * (Math::Pi() / 180.0f));
	state_.rotation = Multiply(startRotation_, leapPitch);

	// 武器オフセット
	if (t <= 0.5f) { // 上昇中
		const float weaponT = t / 0.5f;
		state_.weaponPosition = Math::Lerp(
			component.weaponOffset,
			component.weaponOffset, weaponT);

	} else { // 降下中
		state_.weaponPosition = component.weaponOffset;
	}

	// フェーズ遷移
	if (t >= 1.0f) {
		constexpr float kImpactRadius = 2.0f;
		constexpr float kImpactStrength = 3.0f;
		boss_->GetGroundOcean()->AddImpactSplash(targetPosition_, kImpactRadius, kImpactStrength);

		// 着地時は targetPosition にスナップして誤差を除去
		state_.position = targetPosition_;

		// 次のフェーズへ
		state_.phaseTimer = 0.0f;
		Service::Audio::StartSound("BossJumpSmash");
		phase_ = Phase::Strike;
	}
}

///-------------------------------------------///
/// 着地後にボスを前傾させて武器を叩きつける
///-------------------------------------------///
void BossJumpSmashAttackState::UpdateStrike() {
	const auto& component = boss_->GetComponentParameters().jumpSmashAttack;

	// フェーズの経過時間を進行率に変換する。
	const float rawT = (component.strikeDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.strikeDuration, 1.0f)
		: 1.0f;
	const float t = Easing::EaseInQuad(rawT);

	// 回転の補間
	const float startAngle = -component.leapDescentPitch;
	const float endAngle = component.strikeForwardPitch;
	const float currentAngle = startAngle + (endAngle - startAngle) * t;
	const Quaternion strikePitch = Math::RotateX(currentAngle * (Math::Pi() / 180.0f));
	state_.rotation = Multiply(startRotation_, strikePitch);

	// 現在の姿勢に合わせて武器のオフセットを設定する。
	state_.weaponPosition = Math::Lerp(
		component.weaponOffset,
		component.weaponOffset, t);

	// 着地済みのため移動なし
	state_.velocity = {};

	// フェーズ遷移
	if (rawT >= 1.0f) {
		state_.phaseTimer = 0.0f;
		if (component.holdDownDuration > 0.0f) {
			phase_ = Phase::HoldDown;
		} else {
			phase_ = Phase::Recovery;
		}
	}
}

///-------------------------------------------///
/// 叩きつけ後の姿勢と武器位置を一定時間保つ
///-------------------------------------------///
void BossJumpSmashAttackState::UpdateHoldDown() {
	const auto& component = boss_->GetComponentParameters().jumpSmashAttack;

	// フェーズの経過時間を進行率に変換する。
	const float t = (component.holdDownDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.holdDownDuration, 1.0f)
		: 1.0f;

	// 終了時点で固定
	const Quaternion holdPitch = Math::RotateX(component.strikeForwardPitch * (Math::Pi() / 180.0f));
	state_.rotation = Multiply(startRotation_, holdPitch);
	state_.weaponPosition = component.weaponOffset;
	state_.velocity = {};

	// フェーズ遷移
	if (t >= 1.0f) {
		state_.phaseTimer = 0.0f;
		phase_ = Phase::Recovery;
	}
}

///-------------------------------------------///
/// 叩きつけの姿勢と武器位置を通常状態へ戻す
///-------------------------------------------///
void BossJumpSmashAttackState::UpdateRecovery() {
	const auto& component = boss_->GetComponentParameters().jumpSmashAttack;

	// フェーズの経過時間を進行率に変換する。
	const float t = (component.recoveryDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.recoveryDuration, 1.0f)
		: 1.0f;

	// 回転の補間
	const Quaternion strikeEndRot = Multiply(startRotation_, Math::RotateX(component.strikeForwardPitch * (Math::Pi() / 180.0f)));
	state_.rotation = Math::SLerp(strikeEndRot, startRotation_, t);

	// 現在の姿勢に合わせて武器のオフセットを設定する。
	state_.weaponPosition = Math::Lerp(
		component.weaponOffset,
		component.weaponOffset, t);

	// velocity
	state_.velocity = {};

	// フェーズ遷移
	if (t >= 1.0f) {
		phase_ = Phase::Finished;
		isFinished_ = true;
	}
}

///-------------------------------------------///
/// 跳躍の進行率から放物線の高さを求める
///-------------------------------------------///
float BossJumpSmashAttackState::CalcParabolaHeight(float t) const {
	const float ct = std::clamp(t, 0.0f, 1.0f);
	return boss_->GetComponentParameters().jumpSmashAttack.leapArcHeight * 4.0f * ct * (1.0f - ct);
}
