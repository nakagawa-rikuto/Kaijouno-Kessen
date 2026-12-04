#include "BossParabolicShotState.h"
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
#include "application/Game/Entity/Enemy/BossEnemy/State/Move/BossMoveState.h"
#include "application/Game/Entity/Player/Player.h"
#include "application/Game/Object/GameGround/GroundOcean.h"
#include "Math/sMath.h"
#include <algorithm>
#include <cmath>

void BossParabolicShotState::Enter(BossEnemy* enemy) {
	boss_ = enemy;
	boss_->SetVelocity({});
	const auto& component = boss_->GetComponentParameters().parabolicShotAttack;
	lockOnTime_ = component.trebleDuration;
	warningArea_.SetRadius(4.0f);

	bullet_ = std::make_unique<BossEnemyBullet>();
	bullet_->Initialize();
	bullet_->Create(boss_->GetTransform().translate, component.trebleDuration + component.lifeTime);
}

void BossParabolicShotState::Update() {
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

void BossParabolicShotState::Finalize() {
	bullet_.reset();
	warningArea_.Hide();
	boss_->SetParabolicShotCooldown();
	BossState::Finalize();
}

void BossParabolicShotState::UpdateLockOn() {
	const auto& component = boss_->GetComponentParameters().parabolicShotAttack;
	const auto& player = *boss_->GetPlayer();
	const Vector3 playerPosition = player.GetTransform().translate;
	warningArea_.SetPosition({ playerPosition.x, player.GetGroundYPos(), playerPosition.z });
	warningArea_.Show();

	const Vector3 bossPosition = boss_->GetTransform().translate;
	bullet_->UpdatePosition(bossPosition);

	Vector3 direction = playerPosition - bossPosition;
	direction.y = 0.0f;
	if (Length(direction) > 0.001f) {
		const Quaternion targetRotate = Math::DirectionToQuaternion({ 0.0f, 0.0f, 1.0f }, Normalize(direction));
		const float t = (std::min)(component.rotationSpeed * boss_->GetDeltaTime(), 1.0f);
		boss_->SetRotate(Math::SLerp(boss_->GetTransform().rotate, targetRotate, t));
	}

	lockOnTime_ -= boss_->GetDeltaTime();
	if (lockOnTime_ <= 0.0f) {
		StartFlight(bossPosition);
	}
}

void BossParabolicShotState::StartFlight(const Vector3& position) {
	const auto& component = boss_->GetComponentParameters().parabolicShotAttack;
	launchPosition_ = position;
	gravity_ = (std::max)(component.gravity, 0.0f);
	stopOnLanding_ = component.enableGroundHit;

	const Vector3 displacement = warningArea_.GetPosition() - launchPosition_;
	const float distance = Length(Vector3{ displacement.x, 0.0f, displacement.z });
	const float angle = std::clamp(component.launchAngle, 0.0f, 89.0f) * (Math::Pi() / 180.0f);
	const float height = distance * std::tan(angle) - displacement.y;
	constexpr float kMinFlightTime = 0.01f;
	const float lifetime = (std::max)(component.lifeTime, kMinFlightTime);
	const float angleTime = gravity_ > 0.0f ? std::sqrt(2.0f * (std::max)(height, 0.0f) / gravity_) : lifetime;

	// 既存の水平速度上限は1フレームあたりの設定値。秒単位の弾道に換算する。
	constexpr float kReferenceFrameRate = 60.0f;
	const float maxHorizontalSpeed = (std::max)(component.maxHorizontalSpeed * kReferenceFrameRate, 0.01f);
	const float speedLimitedTime = distance / maxHorizontalSpeed;
	// 制約が両立しない場合も、寿命内に予告地点へ到達させる。
	landingTime_ = std::clamp((std::max)(angleTime, speedLimitedTime), kMinFlightTime, lifetime);
	flightDuration_ = stopOnLanding_ ? landingTime_ : lifetime;
	phase_ = Phase::Flying;
}

void BossParabolicShotState::UpdateFlying() {
	flightTime_ = (std::min)(flightTime_ + boss_->GetDeltaTime(), flightDuration_);
	const Vector3& target = warningArea_.GetPosition();
	if (stopOnLanding_ && flightTime_ >= landingTime_) {
		bullet_->UpdatePosition(target);
		boss_->GetGroundOcean()->AddImpactSplash(target, 3.0f, 1.0f);
	} else {
		// 予告地点までの直線に、発射点と着弾点で高さがゼロになる放物線を加える。
		Vector3 position = launchPosition_ + (target - launchPosition_) * (flightTime_ / landingTime_);
		position.y += 0.5f * gravity_ * flightTime_ * (landingTime_ - flightTime_);
		bullet_->UpdatePosition(position);
	}

	if (flightTime_ >= flightDuration_) {
		// 最後の位置で描画・衝突判定を行い、次の更新で弾と予告を一緒に消す。
		phase_ = Phase::Finished;
	}
}
