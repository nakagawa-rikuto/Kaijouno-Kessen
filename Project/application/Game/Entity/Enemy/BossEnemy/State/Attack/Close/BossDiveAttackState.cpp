///===Include===///
// 対応するヘッダー
#include "BossDiveAttackState.h"
// サービス
#include "Service/Audio.h"
// BossEnemy
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// GroundOcean
#include <application/Game/Object/GameGround/GroundOcean.h>
// State
#include <application/Game/Entity/Enemy/BossEnemy/State/Move/BossMoveState.h>
// C++
#include <algorithm>
#include <cmath>
// Math
#include <Math/sMath.h>
#include <Math/EasingMath.h>

///-------------------------------------------///
/// ボスの速度をリセットし、ダイブ攻撃を開始する
///-------------------------------------------///
void BossDiveAttackState::Enter(BossEnemy* enemy) {
	boss_ = enemy;

	// 前の行動で設定された移動速度をリセットする。
	boss_->SetVelocity({ 0.0f, 0.0f, 0.0f });

	// 攻撃開始
	StartAttack();
}

///-------------------------------------------///
/// フェーズを進め、ダイブによる位置と姿勢・武器位置をボスに反映する
///-------------------------------------------///
void BossDiveAttackState::Update() {
	// 上昇と落下は補間位置を直接反映する。通常移動の速度は加算しない。
	boss_->SetVelocity({});

	// 非アクティブフェーズ
	if (phase_ == Phase::Idle || phase_ == Phase::Finished) {
		state_.rotation = startRotation_;
		state_.weaponPosition = boss_->GetComponentParameters().diveAttack.weaponOffset;
		isFinished_ = (phase_ == Phase::Finished);
	} else {
		// タイマーの更新
		state_.phaseTimer += boss_->GetDeltaTime();

		// 攻撃の更新
		UpdateAttack();
	}

	// 攻撃中の姿勢をボスに反映する。
	boss_->SetRotate(state_.rotation);

	// 攻撃フェーズに合わせて武器の位置を更新する。
	boss_->GetWeapon().SetTranslate(state_.weaponPosition);

	// 攻撃終了の判定
	if (isFinished_) {
		if (landing_ == Landing::GroundBattle) {
			boss_->BeginGroundBattle();
		}

		// BossMoveStateへ遷移
		boss_->ChangeState(std::make_unique<BossMoveState>());
		return;
	}
}

///-------------------------------------------///
/// 武器を無効化し、ダイブ攻撃のクールダウンを設定する
///-------------------------------------------///
void BossDiveAttackState::Finalize() {
	impactArea_.Hide();

	// 次に同じ攻撃を使えるまでのクールダウンを設定する。
	boss_->SetDiveAttackCooldown();

	// 武器を無効化
	boss_->GetWeapon().SetActive(false);

	BossState::Finalize();
}

///-------------------------------------------///
/// ダイブ開始時の位置と姿勢を保存し、上昇フェーズに入る
///-------------------------------------------///
void BossDiveAttackState::StartAttack() {
	// すでにアクティブな場合は無視
	if (phase_ != Phase::Idle && phase_ != Phase::Finished) return;

	state_.phaseTimer = 0.0f;
	const auto& component = boss_->GetComponentParameters().diveAttack;

	startPosition_ = boss_->GetTransform().translate;
	startRotation_ = boss_->GetTransform().rotate;

	targetPosition_ = boss_->GetPlayer()->GetTransform().translate;
	targetPosition_.y = boss_->GetGroundYPos() + boss_->GetOBB().halfSize.y;
	if (landing_ == Landing::GroundBattle) {
		Vector3 toTarget = targetPosition_ - startPosition_;
		toTarget.y = 0.0f;
		if (Length(toTarget) > 0.01f) {
			startRotation_ = Math::LookRotation(Normalize(toTarget), { 0.0f, 1.0f, 0.0f });
		}
	}
	risePosition_ = startPosition_;
	risePosition_.y += (std::max)(0.0f, component.riseHeight);
	impactArea_.SetPosition({ targetPosition_.x, boss_->GetGroundYPos(), targetPosition_.z });
	impactArea_.SetRadius(component.impactRadius);
	impactArea_.Show();
	phase_ = Phase::Rise;
}

///-------------------------------------------///
/// 上昇・落下・着地攻撃・姿勢の復帰をフェーズごとに進める
///-------------------------------------------///
void BossDiveAttackState::UpdateAttack() {
	// 現在の攻撃フェーズに対応する処理を呼び出す。
	switch (phase_) {
	case Phase::Rise:
		UpdateRise();
		break;
	case Phase::Fall:
		UpdateFall();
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
	case Phase::GroundedPause:
		UpdateGroundedPause();
		break;
	default: break;
	}
}

///-------------------------------------------///
/// ボスを震わせながら上昇させ、頂点で落下へ切り替える
///-------------------------------------------///
void BossDiveAttackState::UpdateRise() {
	const auto& component = boss_->GetComponentParameters().diveAttack;
	const float rawT = component.shakeDuration > 0.0f ? (std::min)(state_.phaseTimer / component.shakeDuration, 1.0f) : 1.0f;

	// 上昇の開始と終了で震えをゼロにし、頂点で落下につなぐ。
	const float envelope = 4.0f * rawT * (1.0f - rawT);
	const float oscillation = std::sin(state_.phaseTimer * 55.0f) * component.shakeAmplitude * envelope;
	Vector3 nextPosition = Math::Lerp(startPosition_, risePosition_, Easing::EaseOutQuad(rawT));
	nextPosition.x += oscillation;
	nextPosition.z -= oscillation * 0.5f;
	boss_->SetTranslate(nextPosition);

	// 回転・武器は開始時のまま
	state_.rotation = startRotation_;
	state_.weaponPosition = component.weaponOffset;

	if (rawT >= 1.0f) {
		state_.phaseTimer = 0.0f;
		phase_ = Phase::Fall;
	}
}

///-------------------------------------------///
/// 目標地点へ降下させ、着地の演出と次のフェーズへの切り替えを行う
///-------------------------------------------///
void BossDiveAttackState::UpdateFall() {
	const auto& component = boss_->GetComponentParameters().diveAttack;
	const float rawT = component.fallDuration > 0.0f ? (std::min)(state_.phaseTimer / component.fallDuration, 1.0f) : 1.0f;
	const float t = Easing::EaseInCubic(rawT);

	// 位置計算（上空の位置 → 目標位置へ直線的に落下）
	boss_->SetTranslate(Math::Lerp(risePosition_, targetPosition_, t));

	// 回転（落下先の方向を向く）
	Vector3 toTarget = targetPosition_ - risePosition_;
	toTarget.y = 0.0f;
	if (Length(toTarget) > 0.01f) {
		state_.rotation = Math::LookRotation(Normalize(toTarget), Vector3(0.0f, 1.0f, 0.0f));
	} else {
		state_.rotation = startRotation_;
	}

	state_.weaponPosition = component.weaponOffset;

	// フェーズ遷移
	if (rawT >= 1.0f) {
		if (impactArea_.Contains(boss_->GetPlayer()->GetTransform().translate)) {
			boss_->GetPlayer()->ReceiveDamage(1, targetPosition_);
		}
		impactArea_.Hide();
		Service::Audio::StartSound("BossDive");
		constexpr float kImpactRadius = 4.0f;
		constexpr float kImpactStrength = 1.5f;
		boss_->GetGroundOcean()->AddImpactSplash(targetPosition_, kImpactRadius, kImpactStrength);
		if (landing_ == Landing::GroundBattle) {
			phase_ = Phase::Finished;
			isFinished_ = true;
			return;
		}

		// タイマーをリセット
		state_.phaseTimer = 0.0f;

		// ストライクへ遷移
		phase_ = Phase::Strike;
	}
}

///-------------------------------------------///
/// 着地時の前傾と武器位置を更新する
///-------------------------------------------///
void BossDiveAttackState::UpdateStrike() {
	const auto& component = boss_->GetComponentParameters().diveAttack;

	// フェーズの経過時間を進行率に変換する。
	const float rawT = (component.strikeDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.strikeDuration, 1.0f)
		: 1.0f;
	const float t = Easing::EaseInQuad(rawT);

	// 落下時の向きを基準に前傾させる
	const float currentAngle = component.strikeForwardPitch * t;
	const Quaternion strikePitch = Math::RotateX(currentAngle * (Math::Pi() / 180.0f));
	state_.rotation = Multiply(state_.rotation, strikePitch);

	state_.weaponPosition = component.weaponOffset;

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
/// 着地攻撃を終えた位置と姿勢を保つ
///-------------------------------------------///
void BossDiveAttackState::UpdateHoldDown() {
	const auto& component = boss_->GetComponentParameters().diveAttack;

	// フェーズの経過時間を進行率に変換する。
	const float t = (component.holdDownDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.holdDownDuration, 1.0f)
		: 1.0f;

	// 終了時点の姿勢・武器位置を維持
	state_.weaponPosition = component.weaponOffset;

	// フェーズ遷移
	if (t >= 1.0f) {
		state_.phaseTimer = 0.0f;
		phase_ = Phase::Recovery;
	}
}

///-------------------------------------------///
/// 前傾した姿勢と武器位置を攻撃前の状態へ戻す
///-------------------------------------------///
void BossDiveAttackState::UpdateRecovery() {
	const auto& component = boss_->GetComponentParameters().diveAttack;

	// フェーズの経過時間を進行率に変換する。
	const float t = (component.recoveryDuration > 0.0f)
		? (std::min)(state_.phaseTimer / component.recoveryDuration, 1.0f)
		: 1.0f;

	// 回転を開始時の基底回転へ戻す
	state_.rotation = Math::SLerp(state_.rotation, startRotation_, t);

	state_.weaponPosition = component.weaponOffset;

	// フェーズ遷移
	if (t >= 1.0f) {
		if (landing_ == Landing::Strike && component.groundedPauseDuration > 0.0f) {
			state_.phaseTimer = 0.0f;
			phase_ = Phase::GroundedPause;
		} else {
			phase_ = Phase::Finished;
			isFinished_ = true;
		}
	}
}

///-------------------------------------------///
/// 空中戦のダイブ後、近接攻撃の猶予として一定時間地上で停止する
///-------------------------------------------///
void BossDiveAttackState::UpdateGroundedPause() {
	const auto& component = boss_->GetComponentParameters().diveAttack;
	state_.weaponPosition = component.weaponOffset;
	boss_->SetVelocity({});

	if (state_.phaseTimer >= component.groundedPauseDuration) {
		phase_ = Phase::Finished;
		isFinished_ = true;
	}
}
