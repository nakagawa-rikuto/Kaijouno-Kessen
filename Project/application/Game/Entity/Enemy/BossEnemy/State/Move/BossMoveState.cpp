///===Include===///
// 対応するヘッダー
#include "BossMoveState.h"
// サービス
#include "Service/Audio.h"
// BossEnemy
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// GroundOcean
#include <application/Game/Object/GameGround/GroundOcean.h>
// State
#include <application/Game/Entity/Enemy/BossEnemy/State/Attack/Close/BossRotateAttackState.h>
#include <application/Game/Entity/Enemy/BossEnemy/State/Attack/Close/BossDownwarAttackState.h>
#include <application/Game/Entity/Enemy/BossEnemy/State/Attack/Close/BossJumpSmashAttackState.h>
#include <application/Game/Entity/Enemy/BossEnemy/State/Attack/Close/BossDiveAttackState.h>
#include <application/Game/Entity/Enemy/BossEnemy/State/Attack/Long/BossOrbitingOrbsState.h>
#include <application/Game/Entity/Enemy/BossEnemy/State/Attack/Long/BossParabolicShotState.h>
#include <application/Game/Entity/Enemy/BossEnemy/State/Attack/Long/BossMissileAttackState.h>
// C++
#include <algorithm>
#include <cmath>
// Math
#include <Math/sMath.h>

///-------------------------------------------///
/// ボスを参照し、移動開始時の速度をリセットする
///-------------------------------------------///
void BossMoveState::Enter(BossEnemy* enemy) {
	boss_ = enemy;

	// 前の行動で設定された移動速度をリセットする。
	boss_->SetVelocity({ 0.0f, 0.0f, 0.0f });
}

///-------------------------------------------///
/// 接地と攻撃条件を確認し、行動を切り替えなければ移動と波紋を更新する
///-------------------------------------------///
void BossMoveState::Update() {
	// 地上戦への移行後、ボスが着地するまで新しい攻撃の選択を保留する。
	if (!boss_->IsFirstPhase()) {
		const float groundCenterY = boss_->GetGroundYPos() + boss_->GetOBB().halfSize.y;
		if (boss_->GetTransform().translate.y > groundCenterY + 0.05f) {
			// 空中からの降下を進め、水面に波紋を出す。
			UpdateMove();
			boss_->GetGroundOcean()->AddRipple(boss_->GetTransform().translate, 1.0f, 1.0f);
			return;
		}
	}

	// 射程とクールダウンを確認し、実行できる攻撃があれば切り替える。
	if (ChangeStateIfNeeded()) {
		return;
	}

	// 攻撃を切り替えなかった場合は周回移動を進める。
	UpdateMove();

	// 波紋の生成
	boss_->GetGroundOcean()->AddRipple(boss_->GetTransform().translate, 1.0f, 0.8f);
}

///-------------------------------------------///
/// 空中移動音を停止し、移動ステートのボス参照を解除する
///-------------------------------------------///
void BossMoveState::Finalize() {
	Service::Audio::StopSound("BossAirMove");
	BossState::Finalize();
}

///-------------------------------------------///
/// プレイヤーとの距離に応じて接近・周回し、ボスの高さと向きを更新する
///-------------------------------------------///
void BossMoveState::UpdateMove() {
	const auto& component = boss_->GetComponentParameters().move;
	const bool isAirBattle = boss_->IsFirstPhase();
	const float orbitRadius = isAirBattle ? kAirOrbitRadius : kGroundOrbitRadius;
	const float moveSpeed = (std::max)(component.moveSpeed, 0.0f);
	const Vector3 bossPosition = boss_->GetTransform().translate;

	// 周回の基準になるプレイヤーとの水平距離と向きを求める。
	Vector3 fromPlayer = bossPosition - boss_->GetPlayer()->GetTransform().translate;
	fromPlayer.y = 0.0f;
	const float distance = Length(fromPlayer);
	constexpr float kDirectionEpsilon = 0.001f;
	if (distance > kDirectionEpsilon) {
		directionToPlayer_ = -fromPlayer / distance;
	}

	// 周回半径まで接近し、プレイヤーが内側に入ってきたら外側へ離れる。
	const float radialStep = std::clamp(orbitRadius - distance, -moveSpeed, moveSpeed);
	const float nextDistance = distance + radialStep;
	Vector3 nextOffset = -directionToPlayer_ * nextDistance;
	if (distance <= orbitRadius + kDirectionEpsilon) {
		// 半径の調整に使わなかった移動量で、プレイヤーの周囲を回る。
		const float orbitStep = std::sqrt((std::max)(moveSpeed * moveSpeed - radialStep * radialStep, 0.0f));
		const float angle = orbitStep / orbitRadius;
		const float cosAngle = std::cos(angle);
		const float sinAngle = std::sin(angle);
		nextOffset = { nextOffset.x * cosAngle - nextOffset.z * sinAngle, 0.0f,
			nextOffset.x * sinAngle + nextOffset.z * cosAngle };
	}

	// 水平移動に、戦闘フェーズに応じた上下方向の速度を加える。
	Vector3 velocity = nextOffset - fromPlayer;
	if (isAirBattle) {
		// 前半は地面から一定の高さを保ってホバリングする
		const float targetY = boss_->GetGroundYPos() + boss_->GetOBB().halfSize.y + kHoverHeight;
		const float verticalCorrection = targetY - bossPosition.y;
		velocity.y = std::clamp(verticalCorrection, -moveSpeed, moveSpeed);
	} else {
		velocity.y = boss_->GetVelocity().y; // 後半は地上移動
	}
	boss_->SetVelocity(velocity);

	const bool isAirborne = isAirBattle ||
		bossPosition.y > boss_->GetGroundYPos() + boss_->GetOBB().halfSize.y + 0.05f;
	const bool isMoving = Length(velocity) > kDirectionEpsilon;
	if (isAirborne && isMoving) {
		Service::Audio::StartSound("BossAirMove", true);
	} else {
		Service::Audio::StopSound("BossAirMove");
	}

	waterMoveSoundCooldown_ -= boss_->GetDeltaTime();
	if (!isAirborne && isMoving && waterMoveSoundCooldown_ <= 0.0f) {
		Service::Audio::StartSound("BossWaterMove");
		waterMoveSoundCooldown_ = 0.44f;
	}

	// プレイヤーの方を徐々に向くように回転を計算
	const Vector3 forward = { 0.0f, 0.0f, 1.0f }; // ボスの正面方向（Z軸）
	const Quaternion targetRotate = Math::DirectionToQuaternion(forward, directionToPlayer_);
	const float t = (std::min)(component.rotationSpeed * boss_->GetDeltaTime(), 1.0f);
	Quaternion rotate = Math::SLerp(boss_->GetTransform().rotate, targetRotate, t);
	boss_->SetRotate(rotate);
}

///-------------------------------------------///
/// 戦闘フェーズ・距離・クールダウンに応じて次の攻撃を選ぶ
///-------------------------------------------///
bool BossMoveState::ChangeStateIfNeeded() {
#ifdef USE_IMGUI
	if (boss_->IsDebugAttackMode()) {
		return false;
	}
#endif
	if (boss_->IsFirstPhase()) {
		// ホバリングの高さを除いた水平距離で攻撃を選ぶ。
		Vector3 toPlayer = boss_->GetPlayer()->GetTransform().translate - boss_->GetTransform().translate;
		toPlayer.y = 0.0f;
		const float distance = Length(toPlayer);
		if (boss_->CanDiveAttack(distance)) {
			boss_->ChangeState(std::make_unique<BossDiveAttackState>());
			return true;
		}
		const float groundCenterY = boss_->GetGroundYPos() + boss_->GetOBB().halfSize.y;
		if (boss_->GetTransform().translate.y > groundCenterY + 0.05f && boss_->CanMissileAttack(distance)) {
			boss_->ChangeState(std::make_unique<BossMissileAttackState>());
			return true;
		}
		return false;
	}

	// 地上戦で使える攻撃を距離と優先順に従って調べる。
	const float dist = CalcDistToPlayer();
#ifdef DEBUG
	if (boss_->CanParabolicShot(dist)) {
		// ParabolicShot攻撃へ遷移
		boss_->ChangeState(std::make_unique<BossParabolicShotState>());
		return true;
	}
#else
	// 遷移状態の判定
	if (boss_->CanRotateAttack(dist)) {
		// Rotate攻撃へ遷移
		boss_->ChangeState(std::make_unique<BossRotateAttackState>());
		return true;
	} else if (boss_->CanDownSwingAttack(dist)) {
		// Downswing攻撃へ遷移
		boss_->ChangeState(std::make_unique<BossDownwarAttackState>());
		return true;
	} else if (boss_->CanParabolicShot(dist)) {
		// ParabolicShot攻撃へ遷移
		boss_->ChangeState(std::make_unique<BossParabolicShotState>());
		return true;
	} else if (boss_->CanOrbitingOrbs(dist)) {
		// OrbitingOrbs攻撃へ遷移
		boss_->ChangeState(std::make_unique<BossOrbitingOrbsState>());
		return true;
	} else if (boss_->CanDiveAttack(dist)) {
		// Dive攻撃へ遷移
		boss_->ChangeState(std::make_unique<BossDiveAttackState>());
		return true;
	} else if (boss_->CanJumpSmashAttack(dist)) {
		// JumpSmash攻撃へ遷移
		boss_->ChangeState(std::make_unique<BossJumpSmashAttackState>());
		return true;
	}
#endif // DEBUG
	return false;
}
