#pragma once
#include "application/Game/Entity/Enemy/BossEnemy/Bullet/BossEnemyBullet.h"
#include "application/Game/Entity/Enemy/BossEnemy/Range/BossDangerArea.h"
#include "application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h"
#include <memory>

/// 地上戦の放物線攻撃を処理するステート
class BossParabolicShotState : public BossState {
public:
	void Enter(BossEnemy* enemy) override;
	void Update() override;
	void Finalize() override;

private:
	enum class Phase {
		LockOn,
		Flying,
		Finished
	};
	Phase phase_ = Phase::LockOn;

	std::unique_ptr<BossEnemyBullet> bullet_;
	BossDangerArea warningArea_;
	Vector3 launchPosition_{};
	float lockOnTime_ = 0.0f;
	float flightTime_ = 0.0f;
	float landingTime_ = 0.0f;
	float flightDuration_ = 0.0f;
	float gravity_ = 0.0f;
	bool stopOnLanding_ = true;

	void UpdateLockOn();
	void StartFlight(const Vector3& position);
	void UpdateFlying();
};
