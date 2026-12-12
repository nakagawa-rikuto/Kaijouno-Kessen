#pragma once
///===Include===///
// ゲーム
#include <application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h>
// 数学
#include "Math/Vector3.h"

///=====================================================///
/// BossMoveState
/// ボスの移動状態を表すクラス
///=====================================================///
class BossMoveState : public BossState {
public:
	static constexpr float kHoverHeight = 12.0f;

	/// <summary>
	/// 移動ステートを破棄する。
	/// </summary>
	~BossMoveState() override = default;

	/// <summary>
	/// ボスを参照し、移動開始時の速度をリセットする。
	/// </summary>
	/// <param name="enemy">状態に入るボスエネミーへのポインタ。</param>
	void Enter(BossEnemy* enemy) override;

	/// <summary>
	/// 接地と攻撃条件を確認し、行動を切り替えなければ移動と波紋を更新する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 空中移動音を停止し、移動ステートのボス参照を解除する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ変数===///
	static constexpr float kAirOrbitRadius = 24.0f;
	static constexpr float kGroundOrbitRadius = 12.0f;
	float waterMoveSoundCooldown_ = 0.0f;
	Vector3 directionToPlayer_{ 0.0f, 0.0f, 1.0f };

private: ///===メンバ関数===///
	/// <summary>
	/// プレイヤーとの距離に応じて接近・周回し、ボスの高さと向きを更新する。
	/// </summary>
	void UpdateMove();

	/// <summary>
	/// 戦闘フェーズ・距離・クールダウンに応じて次の攻撃を選ぶ。
	/// </summary>
	/// <returns>状態を変更した場合はtrueを返す。</returns>
	bool ChangeStateIfNeeded();
};
