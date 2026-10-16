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
	// 武器を有効化
	boss_->GetWeapon().SetActive(true);
}

///-------------------------------------------///  
/// 更新時に呼び出す
///-------------------------------------------///
void BossDiveAttackState::Update() {
	// 毎フレーム速度をリセット
	state_.velocity = { 0.0f, 0.0f, 0.0f };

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
	// 速度の反映
	boss_->SetVelocity(state_.velocity);

	// 回転の反映
	boss_->SetRotate(state_.rotation);

	// 武器のオフセットを反映
	boss_->GetWeapon().SetTranslate(state_.weaponPosition);

	// 攻撃終了の判定
	if (isFinished_) {
		// BossMoveStateへ遷移
		boss_->ChangeState(std::make_unique<BossMoveState>());
		return;
	}
}

///-------------------------------------------/// 
/// 終了時に呼び出す
///-------------------------------------------///
void BossDiveAttackState::Finalize() {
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
	state_.position = boss_->GetTransform().translate;

	startPosition_ = boss_->GetTransform().translate;
	startRotation_ = boss_->GetTransform().rotate;

	phase_ = Phase::RiseUp;
}

///-------------------------------------------/// 
/// 攻撃の更新を実行（フェーズのディスパッチ）
///-------------------------------------------///
void BossDiveAttackState::UpdateAttack() {
	/// ===Phase毎の処理=== ///
	switch (phase_) {
	case Phase::RiseUp:
		UpdateRiseUp();
		break;
	case Phase::Aim:
		UpdateAim();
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
/// RiseUp（その場で上昇する）
///-------------------------------------------///
void BossDiveAttackState::UpdateRiseUp() {
	// t
	const float rawT = (boss_->GetComponentParameters().diveAttack.riseDuration > 0.0f) ? (std::min)(state_.phaseTimer / boss_->GetComponentParameters().diveAttack.riseDuration, 1.0f) : 1.0f;
	const float t = Easing::EaseOutQuad(rawT);

	/// ===位置計算（真上に上昇）=== ///
	const Vector3 nextPosition = Vector3{
		startPosition_.x,
		startPosition_.y + boss_->GetComponentParameters().diveAttack.riseHeight * t,
		startPosition_.z
	};
	state_.velocity = nextPosition - state_.position;
	state_.position = nextPosition;

	// 回転・武器は開始時のまま
	state_.rotation = startRotation_;
	state_.weaponPosition = boss_->GetComponentParameters().diveAttack.weaponOffset;

	// フェーズ遷移
	if (rawT >= 1.0f) {
		// 上昇しきった位置を記録
		risePosition_ = state_.position;
		// タイマーをリセット
		state_.phaseTimer = 0.0f;
		// 狙いフェーズへ
		phase_ = Phase::Aim;
	}
}

///-------------------------------------------/// 
/// Aim（上空で静止し、Playerの位置を狙う）
///-------------------------------------------///
void BossDiveAttackState::UpdateAim() {
	// t
	const float t = (boss_->GetComponentParameters().diveAttack.aimDuration > 0.0f) ? (std::min)(state_.phaseTimer / boss_->GetComponentParameters().diveAttack.aimDuration, 1.0f) : 1.0f;

	// 空中で静止（移動なし）
	state_.velocity = { 0.0f, 0.0f, 0.0f };
	state_.rotation = startRotation_;
	state_.weaponPosition = boss_->GetComponentParameters().diveAttack.weaponOffset;

	// フェーズ遷移
	if (t >= 1.0f) {
		// Playerの位置を取得し、落下目標に設定（Y座標は開始時の地面高さに合わせる）
		targetPosition_ = boss_->GetPlayer()->GetTransform().translate;
		targetPosition_.y = startPosition_.y;

		// タイマーをリセット
		state_.phaseTimer = 0.0f;
		// 落下フェーズへ
		phase_ = Phase::Fall;
	}
}

///-------------------------------------------/// 
/// Fall（狙った位置へ落下する）
///-------------------------------------------///
void BossDiveAttackState::UpdateFall() {
	// t
	const float rawT = (boss_->GetComponentParameters().diveAttack.fallDuration > 0.0f) ? (std::min)(state_.phaseTimer / boss_->GetComponentParameters().diveAttack.fallDuration, 1.0f) : 1.0f;
	// 落下は重力で加速するイメージのためEaseInを使用
	const float t = Easing::EaseInQuad(rawT);

	/// ===位置計算（上空の位置 → 目標位置へ直線的に落下）=== ///
	const Vector3 nextPosition = Math::Lerp(risePosition_, targetPosition_, t);
	state_.velocity = nextPosition - state_.position;
	state_.position = nextPosition;

	/// ===回転（落下先の方向を向く）=== ///
	Vector3 toTarget = targetPosition_ - risePosition_;
	toTarget.y = 0.0f;
	if (Length(toTarget) > 0.01f) {
		state_.rotation = Math::LookRotation(Normalize(toTarget), Vector3(0.0f, 1.0f, 0.0f));
	} else {
		state_.rotation = startRotation_;
	}

	state_.weaponPosition = boss_->GetComponentParameters().diveAttack.weaponOffset;

	// フェーズ遷移
	if (rawT >= 1.0f) {
		// 波紋を生成
		boss_->GetGroundOcean()->AddRipple(targetPosition_, 1.0f, 0.1f);
		boss_->GetGroundOcean()->AddRipple(boss_->GetWeapon().GetWorldTranslate(), 1.5f, 0.5f);
		// 着地時は目標位置にスナップして誤差を除去
		state_.position = targetPosition_;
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

	// 着地済みのため移動なし
	state_.velocity = {};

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
	state_.velocity = {};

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

	state_.velocity = {};

	// フェーズ遷移
	if (t >= 1.0f) {
		phase_ = Phase::Finished;
		isFinished_ = true;
	}
}