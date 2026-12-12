#pragma once
///===Include===///
// ゲーム
#include <application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h>
// 数学
#include <Math/Vector3.h>
#include <Math/Quaternion.h>

///=====================================================///
/// BossJumpSmashAttackState
/// ジャンプして叩きつける攻撃の状態を表すクラス
///=====================================================///
class BossJumpSmashAttackState : public BossState {
public:
	/// <summary>
	/// ジャンプ叩きつけステートを破棄する。
	/// </summary>
	~BossJumpSmashAttackState() override = default;

	/// <summary>
	/// 距離に応じた目標位置を設定し、武器を有効にして攻撃を開始する。
	/// </summary>
	/// <param name="enemy">状態に入るボスエネミーへのポインタ。</param>
	void Enter(BossEnemy* enemy) override;

	/// <summary>
	/// 跳躍と着地のフェーズを進め、速度・姿勢・武器位置を反映する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 武器を無効化し、ジャンプ叩きつけのクールダウンを設定する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ変数===///
	/// ===フェーズ=== ///
	enum class Phase {
		Idle,        // 非アクティブ（待機）
		LeapWindUp,  // 跳躍前の溜め（屈んで重心を落とす）
		Leap,        // 放物線飛行
		Strike,      // 着地叩きつけ
		HoldDown,    // 叩きつけ余韻（深い前傾を一瞬維持）
		Recovery,    // 正位置へ戻る
		Finished,    // 攻撃終了
	};
	Phase phase_ = Phase::Idle;

	/// ===状態=== ///
	struct State {
		float phaseTimer = 0.0f;    // 現フェーズの経過時間
		float distance = 0.0f;		// 攻撃開始時のBossとPlayerの距離
		Vector3 velocity{};       // 攻撃中の移動速度
		Vector3 position{};       // 攻撃中のワールド座標位置
		Quaternion rotation{};    // 攻撃中の回転
		Vector3 weaponPosition{}; // 攻撃中の武器位置オフセット
	};
	State state_{};

	// 距離
	float distance_ = 0.0f;

	// 位置
	Vector3 startPosition_{};    // 跳躍開始位置（ワールド座標）
	Vector3 targetPosition_{};   // 着地目標位置（ワールド座標）

	// 回転
	Quaternion startRotation_{};  // 攻撃開始時の基底回転

	// 攻撃終了フラグ
	bool isFinished_ = false;

private: ///===メンバ関数===///
	/// <summary>
	/// 現在位置と向き、距離から跳躍を始める位置と着地位置を設定する。
	/// </summary>
	/// <param name="distance">攻撃開始時のBossとPlayerの距離。攻撃の強さや飛距離に影響します。</param>
	void StartAttack(float distance);

	/// <summary>
	/// 溜め・跳躍・叩きつけ・姿勢の復帰をフェーズごとに進める。
	/// </summary>
	void UpdateAttack();

	/// <summary>
	/// 跳躍前にかがむ姿勢へ補間し、離陸時に波紋を発生させる。
	/// </summary>
	void UpdateLeapWindUp();

	/// <summary>
	/// 放物線に沿って着地点へ移動し、上昇と降下に応じて姿勢を更新する。
	/// </summary>
	void UpdateLeap();

	/// <summary>
	/// 着地後にボスを前傾させて武器を叩きつける。
	/// </summary>
	void UpdateStrike();

	/// <summary>
	/// 叩きつけ後の姿勢と武器位置を一定時間保つ。
	/// </summary>
	void UpdateHoldDown();

	/// <summary>
	/// 叩きつけの姿勢と武器位置を通常状態へ戻す。
	/// </summary>
	void UpdateRecovery();

	/// <summary>
	/// 跳躍の進行率から放物線の高さを求める。
	/// </summary>
	float CalcParabolaHeight(float t) const;
};
