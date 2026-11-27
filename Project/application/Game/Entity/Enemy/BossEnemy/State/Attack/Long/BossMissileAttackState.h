#pragma once
/// ===Include=== ///
#include "application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h"
#include <vector>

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
	void FireDueMissiles();

	std::vector<float> shotAngles_;
	std::size_t shotsFired_ = 0;
	double elapsed_ = 0.0;
	double fireDuration_ = 0.0;
};
