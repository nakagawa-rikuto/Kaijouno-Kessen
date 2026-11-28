#include "BossDiveAttackState.h"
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
/// 開始時に呼び出す
///-------------------------------------------///
void BossDiveAttackState::Enter(BossEnemy* enemy) {
	boss_ = enemy;
	// velocityをリセット
	boss_->SetVelocity({ 0.0f, 0.0f, 0.0f });
	// 攻撃開始
	StartAttack();
}

///-------------------------------------------///  
/// 更新時に呼び出す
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
		/// ===タイマーの更新=== ///
		state_.phaseTimer += boss_->GetDeltaTime();

		/// ===攻撃の更新=== ///
		UpdateAttack();
	}

	/// ===結果の反映=== ///
	// 回転の反映
	boss_->SetRotate(state_.rotation);

	// 武器のオフセットを反映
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
/// 終了時に呼び出す
///-------------------------------------------///
void BossDiveAttackState::Finalize() {
	impactArea_.Hide();
	// タイマーリセット
	boss_->SetDiveAttackCooldown();

	// 武器を無効化
	boss_->GetWeapon().SetActive(false);

	BossState::Finalize();
}

///-------------------------------------------/// 
/// 攻撃開始処理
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
/// 攻撃の更新を実行（フェーズのディスパッチ）
///-------------------------------------------///
void BossDiveAttackState::UpdateAttack() {
	/// ===Phase毎の処理=== ///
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
	default: break;
	}
}

///-------------------------------------------/// 
/// Rise（震えながら上昇する）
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
/// Fall（狙った位置へ落下する）
///-------------------------------------------///
void BossDiveAttackState::UpdateFall() {
	const auto& component = boss_->GetComponentParameters().diveAttack;
	const float rawT = component.fallDuration > 0.0f ? (std::min)(state_.phaseTimer / component.fallDuration, 1.0f) : 1.0f;
	const float t = Easing::EaseInCubic(rawT);

	/// ===位置計算（上空の位置 → 目標位置へ直線的に落下）=== ///
	boss_->SetTranslate(Math::Lerp(risePosition_, targetPosition_, t));

	/// ===回転（落下先の方向を向く）=== ///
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
		// 波紋を生成
		boss_->GetGroundOcean()->AddRipple(targetPosition_, 1.0f, 0.1f);
		boss_->GetGroundOcean()->AddRipple(boss_->GetWeapon().GetWorldTranslate(), 1.5f, 0.5f);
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
/// Strike（着地叩きつけ）
///-------------------------------------------///
void BossDiveAttackState::UpdateStrike() {
	// t
	const float rawT = (boss_->GetComponentParameters().diveAttack.strikeDuration > 0.0f) ? (std::min)(state_.phaseTimer / boss_->GetComponentParameters().diveAttack.strikeDuration, 1.0f) : 1.0f;
	const float t = Easing::EaseInQuad(rawT);

	// 落下時の向きを基準に前傾させる
	const float currentAngle = boss_->GetComponentParameters().diveAttack.strikeForwardPitch * t;
	const Quaternion strikePitch = Math::RotateX(currentAngle * (Math::Pi() / 180.0f));
	state_.rotation = Multiply(state_.rotation, strikePitch);

	state_.weaponPosition = boss_->GetComponentParameters().diveAttack.weaponOffset;

	// フェーズ遷移
	if (rawT >= 1.0f) {
		state_.phaseTimer = 0.0f;
		if (boss_->GetComponentParameters().diveAttack.holdDownDuration > 0.0f) {
			phase_ = Phase::HoldDown;
		} else {
			phase_ = Phase::Recovery;
		}
	}
}

///-------------------------------------------/// 
/// HoldDown（叩きつけ余韻）
///-------------------------------------------///
void BossDiveAttackState::UpdateHoldDown() {
	// t
	const float t = (boss_->GetComponentParameters().diveAttack.holdDownDuration > 0.0f) ? (std::min)(state_.phaseTimer / boss_->GetComponentParameters().diveAttack.holdDownDuration, 1.0f) : 1.0f;

	// 終了時点の姿勢・武器位置を維持
	state_.weaponPosition = boss_->GetComponentParameters().diveAttack.weaponOffset;

	// フェーズ遷移
	if (t >= 1.0f) {
		state_.phaseTimer = 0.0f;
		phase_ = Phase::Recovery;
	}
}

///-------------------------------------------/// 
/// Recovery（戻り）
///-------------------------------------------///
void BossDiveAttackState::UpdateRecovery() {
	// t
	const float t = (boss_->GetComponentParameters().diveAttack.recoveryDuration > 0.0f) ? (std::min)(state_.phaseTimer / boss_->GetComponentParameters().diveAttack.recoveryDuration, 1.0f) : 1.0f;

	// 回転を開始時の基底回転へ戻す
	state_.rotation = Math::SLerp(state_.rotation, startRotation_, t);

	state_.weaponPosition = boss_->GetComponentParameters().diveAttack.weaponOffset;

	// フェーズ遷移
	if (t >= 1.0f) {
		phase_ = Phase::Finished;
		isFinished_ = true;
	}
}
