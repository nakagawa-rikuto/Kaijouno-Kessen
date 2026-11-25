#pragma once
/// ===Include=== ///
#include "application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h"

///=====================================================/// 
/// ボスのミサイル攻撃状態
///=====================================================///
class BossMissileAttackState : public BossState {
public:

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="boss"></param>
	void Enter(BossEnemy* boss) override;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update() override;

	/// <summary>
	/// 終了処理
	/// </summary>
	void Finalize() override;

private:
	float recoveryTimer_ = 0.0f;
};
