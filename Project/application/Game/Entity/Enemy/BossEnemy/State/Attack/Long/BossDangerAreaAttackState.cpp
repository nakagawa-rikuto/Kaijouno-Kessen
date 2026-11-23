#include "BossDangerAreaAttackState.h"
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
#include "application/Game/Entity/Player/Player.h"
#include "application/Game/Entity/Enemy/BossEnemy/State/Move/BossMoveState.h"
#include <algorithm>
#include <random>

void BossDangerAreaAttackState::Enter(BossEnemy* boss) {
	boss_ = boss;
	boss_->SetVelocity({ 0.0f, 0.0f, 0.0f });

	const auto& component = boss_->GetComponentParameters().dangerAreaAttack;
	const uint32_t maxHP = boss_->GetMaxHP();
	const uint32_t hp = (std::min)(boss_->GetHP(), maxHP);
	const uint32_t lostHP = maxHP - hp;
	// 最大HPを分母にするため、今後HP上限を変更しても5%刻みで増える。
	const uint32_t areaCount = (std::min)(1u + (lostHP * 20u) / maxHP, 10u);
	const float extent = (std::max)(component.stageHalfExtent, component.radius);
	const float edge = (std::max)(0.0f, extent - component.radius);
	std::uniform_real_distribution<float> position(-edge, edge);
	std::mt19937 random{ std::random_device{}() };

	areas_.clear();
	areas_.reserve(areaCount);
	for (uint32_t i = 0; i < areaCount; ++i) {
		auto area = std::make_unique<BossDangerArea>();
		area->SetRadius(component.radius);
		area->SetPosition({ position(random), boss_->GetGroundYPos() + 0.05f, position(random) });
		areas_.push_back(std::move(area));
	}
	warningTimer_ = component.warningDuration;
	hasResolved_ = false;
}

void BossDangerAreaAttackState::Update() {
	if (hasResolved_) return;
	warningTimer_ -= boss_->GetDeltaTime();
	if (warningTimer_ > 0.0f) return;

	// 重なった範囲はそれぞれ1ヒットとして合算し、Playerの無敵時間判定は一度だけ行う。
	uint32_t damageCount = 0;
	Vector3 damageSource = boss_->GetTransform().translate;
	const Vector3 playerPosition = boss_->GetPlayer()->GetTransform().translate;
	for (const auto& area : areas_) {
		if (area->Contains(playerPosition)) {
			++damageCount;
			damageSource = area->GetPosition();
		}
	}
	if (damageCount > 0) {
		boss_->GetPlayer()->ReceiveDamage(damageCount, damageSource);
	}
	hasResolved_ = true;
	boss_->ChangeState(std::make_unique<BossMoveState>());
}

void BossDangerAreaAttackState::Draw(MiiEngine::BlendMode mode) {
	for (const auto& area : areas_) {
		area->Draw(mode);
	}
}

void BossDangerAreaAttackState::Finalize() {
	if (boss_) {
		boss_->SetDangerAreaAttackCooldown();
	}
	BossState::Finalize();
}
