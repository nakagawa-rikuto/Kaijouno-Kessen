#pragma once
/// ===Include=== ///
#include <application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h>
#include "Math/Vector3.h"

///=====================================================/// 
/// BossMoveState
/// ボスの移動状態を表すクラス
///=====================================================///
class BossMoveState : public BossState {
public:
	static constexpr float kHoverHeight = 12.0f;

	~BossMoveState() override = default;

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="enemy">状態に入るボスエネミーへのポインタ。</param>
	void Enter(BossEnemy* enemy) override;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update() override;

	/// <summary>
	/// 終了処理
	/// </summary>
	void Finalize() override;

private:

	static constexpr float kAirOrbitRadius = 24.0f;
	static constexpr float kGroundOrbitRadius = 12.0f;
	Vector3 directionToPlayer_{ 0.0f, 0.0f, 1.0f };

private:

	/// <summary>
	/// 移動処理を更新する。
	/// </summary>
	void UpdateMove();

	/// <summary>
	/// Stateの変更が必要か判定して、必要なら変更する。
	/// </summary>
	/// <returns>状態を変更した場合はtrueを返す。</returns>
	bool ChangeStateIfNeeded();
};

