#pragma once

#include "application/Game/Entity/Enemy/BossEnemy/Component/BossComponent.h"
#include "application/Game/Entity/Enemy/BossEnemy/Range/BossDangerArea.h"
#include "application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h"
#include <deque>
#include <random>

class BossDangerAreaAttackState : public BossState {
public:
	void Enter(BossEnemy* boss) override;
	void Update() override;
	void Finalize() override;

private:
	struct PendingArea {
		BossDangerArea area;
		double impactTime;
	};

	static constexpr int kAreaCount = 20;
	BossComponent::DangerAreaAttackComponent component_{};
	std::deque<PendingArea> areas_;
	std::mt19937 random_{std::random_device{}()};
	double elapsed_ = 0.0;
	int placedCount_ = 0;

	void PlaceArea();
	void ResolveDueAreas();
};
