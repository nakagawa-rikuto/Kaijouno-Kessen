#pragma once

#include "application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h"
#include "application/Game/Entity/Enemy/BossEnemy/Range/BossDangerArea.h"
#include <memory>
#include <vector>

class BossDangerAreaAttackState : public BossState {
public:
	void Enter(BossEnemy* boss) override;
	void Update() override;
	void Draw(MiiEngine::BlendMode mode) override;
	void Finalize() override;

private:
	std::vector<std::unique_ptr<BossDangerArea>> areas_;
	float warningTimer_ = 0.0f;
	bool hasResolved_ = false;
};
