#pragma once

#include "application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h"
#include "application/Game/Entity/Enemy/BossEnemy/Range/BossDangerArea.h"
#include <vector>

class BossDangerAreaAttackState : public BossState {
public:
	void Enter(BossEnemy* boss) override;
	void Update() override;
	void Finalize() override;

private:
	std::vector<BossDangerArea> areas_;
	float warningTimer_ = 0.0f;
	bool hasResolved_ = false;
};
