///===Include===///
// 対応するヘッダー
#include "BossParabolicShotState.h"
// サービス
#include "Service/Audio.h"
// ゲーム
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
#include "application/Game/Entity/Enemy/BossEnemy/State/Move/BossMoveState.h"
#include "application/Game/Entity/Player/Player.h"
#include "application/Game/Object/GameGround/GroundOcean.h"
// 数学
#include "Math/sMath.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>
#include <random>

///-------------------------------------------///
/// ロックオンと着弾予告の設定を読み込み、発射する弾を用意する
///-------------------------------------------///
void BossParabolicShotState::Enter(BossEnemy* enemy) {
	boss_ = enemy;
	boss_->SetVelocity({});

	// ロックオン時間と予告範囲の半径を設定する。
	const auto& component = boss_->GetComponentParameters().parabolicShotAttack;
	lockOnTime_ = component.trebleDuration;
	warningArea_.SetRadius(kDangerAreaRadius_);
	projectiles_ = {};
}

///-------------------------------------------///
/// ロックオン・飛行・終了のフェーズに応じた処理を実行する
///-------------------------------------------///
void BossParabolicShotState::Update() {
	// 経過時間に応じて放物弾の状態を更新する。
	switch (phase_) {
	case Phase::LockOn:
		UpdateLockOn();
		break;
	case Phase::Flying:
		UpdateFlying();
		break;
	case Phase::Finished:
		boss_->ChangeState(std::make_unique<BossMoveState>());
		break;
	}
}

///-------------------------------------------///
/// 弾と着弾予告を片付け、放物線攻撃のクールダウンを設定する
///-------------------------------------------///
void BossParabolicShotState::Finalize() {
	for (const auto& projectile : projectiles_) {
		boss_->GetBulletManager().RemoveParabolicBullet(projectile.bulletId);
	}
	projectiles_ = {};
	warningArea_.Hide();
	boss_->SetParabolicShotCooldown();
	BossState::Finalize();
}

///-------------------------------------------///
/// プレイヤーの足元へ予告範囲とボスの向きを合わせ、ロックオン完了時に発射する
///-------------------------------------------///
void BossParabolicShotState::UpdateLockOn() {
	const auto& component = boss_->GetComponentParameters().parabolicShotAttack;

	// プレイヤーの足元を予告範囲で追跡する。
	const auto& player = *boss_->GetPlayer();
	const Vector3 playerPosition = player.GetTransform().translate;
	warningArea_.SetPosition({ playerPosition.x, player.GetGroundYPos(), playerPosition.z });
	warningArea_.Show();

	const Vector3 bossPosition = boss_->GetTransform().translate;

	// ロックオン中はボスを徐々にプレイヤーの方向へ向ける。
	Vector3 direction = playerPosition - bossPosition;
	direction.y = 0.0f;
	if (Length(direction) > 0.001f) {
		const Quaternion targetRotate = Math::DirectionToQuaternion({ 0.0f, 0.0f, 1.0f }, Normalize(direction));
		const float t = (std::min)(component.rotationSpeed * boss_->GetDeltaTime(), 1.0f);
		boss_->SetRotate(Math::SLerp(boss_->GetTransform().rotate, targetRotate, t));
	}

	// 残り時間がなくなったら発射する。
	lockOnTime_ -= boss_->GetDeltaTime();
	if (lockOnTime_ <= 0.0f) {
		StartFlight(bossPosition);
	}
}

///-------------------------------------------///
/// 発射点と着弾点から、放物線の飛行時間と着地条件を決める
///-------------------------------------------///
void BossParabolicShotState::StartFlight(const Vector3& position) {
	const auto& component = boss_->GetComponentParameters().parabolicShotAttack;
	launchPosition_ = position;
	gravity_ = (std::max)(component.gravity, 0.0f);
	stopOnLanding_ = component.enableGroundHit;
	const float angle = std::clamp(component.launchAngle, 0.0f, 89.0f) * (Math::Pi() / 180.0f);
	constexpr float kMinFlightTime = 0.01f;
	const float lifetime = (std::max)(component.lifeTime, kMinFlightTime);

	// 予告円の内側へ均等に散らし、各弾を個別の着地点へ飛ばす。
	std::uniform_real_distribution<float> angleDistribution(0.0f, 2.0f * Math::Pi());
	std::uniform_real_distribution<float> radiusDistribution(0.0f, 1.0f);
	constexpr float kReferenceFrameRate = 60.0f;
	const float maxHorizontalSpeed = (std::max)(component.maxHorizontalSpeed * kReferenceFrameRate, 0.01f);
	for (auto& projectile : projectiles_) {
		const float angleAroundArea = angleDistribution(random_);
		const float radius = kDangerAreaRadius_ * std::sqrt(radiusDistribution(random_));
		projectile.target = warningArea_.GetPosition();
		projectile.target.x += std::cos(angleAroundArea) * radius;
		projectile.target.z += std::sin(angleAroundArea) * radius;

		const Vector3 displacement = projectile.target - launchPosition_;
		const float distance = Length(Vector3{ displacement.x, 0.0f, displacement.z });
		const float height = distance * std::tan(angle) - displacement.y;
		const float angleTime = gravity_ > 0.0f
			? std::sqrt(2.0f * (std::max)(height, 0.0f) / gravity_)
			: lifetime;
		const float speedLimitedTime = distance / maxHorizontalSpeed;
		const float requiredTime = (std::max)(angleTime, speedLimitedTime);
		projectile.landingTime = std::clamp(requiredTime * kFlightTimeScale_, kMinFlightTime, lifetime);
		projectile.flightDuration = stopOnLanding_ ? projectile.landingTime : lifetime;
		projectile.elapsed = 0.0f;
		projectile.completed = false;

		// ロックオン後に発射し、寿命切れが攻撃ステートに先行しない余裕を持たせる。
		projectile.bulletId = boss_->GetBulletManager().SpawnParabolicBullet(
			launchPosition_, projectile.flightDuration + 0.5f, kProjectileRadius_);
	}
	Service::Audio::StartSound("BossParabolicShot");
	phase_ = Phase::Flying;
}

///-------------------------------------------///
/// 放物線上の弾の位置を更新し、着水の演出と飛行終了を処理する
///-------------------------------------------///
void BossParabolicShotState::UpdateFlying() {
	bool allCompleted = true;
	for (auto& projectile : projectiles_) {
		if (projectile.completed) continue;
		projectile.elapsed = (std::min)(projectile.elapsed + boss_->GetDeltaTime(), projectile.flightDuration);

		if (stopOnLanding_ && projectile.elapsed >= projectile.landingTime) {
			boss_->GetBulletManager().UpdateParabolicBulletPosition(projectile.bulletId, projectile.target);
			constexpr float kImpactRadius = 3.0f;
			constexpr float kImpactStrength = 1.0f;
			boss_->GetGroundOcean()->AddImpactSplash(projectile.target, kImpactRadius, kImpactStrength);
			projectile.completed = true;
		} else {
			// 着地点までの直線に、発射点と着地点で高さがゼロになる放物線を加える。
			Vector3 position = launchPosition_ + (projectile.target - launchPosition_)
				* (projectile.elapsed / projectile.landingTime);
			position.y += 0.5f * gravity_ * projectile.elapsed
				* (projectile.landingTime - projectile.elapsed);
			boss_->GetBulletManager().UpdateParabolicBulletPosition(projectile.bulletId, position);
			if (projectile.elapsed >= projectile.flightDuration) {
				projectile.completed = true;
			}
		}
		allCompleted = allCompleted && projectile.completed;
	}

	if (allCompleted) {
		phase_ = Phase::Finished;
	}
}
