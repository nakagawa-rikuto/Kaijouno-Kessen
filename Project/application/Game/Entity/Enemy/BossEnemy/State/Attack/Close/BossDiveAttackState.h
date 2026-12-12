#pragma once
///===Include===///
// ゲーム
#include <application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h>
// 数学
#include <Math/Vector3.h>
#include <Math/Quaternion.h>
// ゲーム
#include <application/Game/Entity/Enemy/BossEnemy/Range/BossDangerArea.h>

///=====================================================///
/// BossDiveAttackState
/// 攻撃開始時のPlayer位置を記録し、震えながら上昇してからそこへ落下する
/// 急降下攻撃の状態を表すクラス
///=====================================================///
class BossDiveAttackState : public BossState {
public:
	enum class Landing { Strike, GroundBattle };

	/// <summary>
	/// ダイブが着地したあとに使う行動を指定する。
	/// </summary>
	explicit BossDiveAttackState(Landing landing = Landing::Strike) : landing_(landing) {}

	/// <summary>
	/// ダイブ攻撃ステートを破棄する。
	/// </summary>
	~BossDiveAttackState() override = default;

	/// <summary>
	/// ボスの速度をリセットし、ダイブ攻撃を開始する。
	/// </summary>
	/// <param name="enemy">状態に入るボスエネミーへのポインタ。</param>
	void Enter(BossEnemy* enemy) override;

	/// <summary>
	/// フェーズを進め、ダイブによる位置と姿勢・武器位置をボスに反映する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 武器を無効化し、ダイブ攻撃のクールダウンを設定する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ変数===///
	Landing landing_;

	/// ===フェーズ=== ///
	enum class Phase {
		Idle,      // 非アクティブ（待機）
		Rise,      // 落下前に震えながら上昇する
		Fall,      // 狙った位置へ落下する
		Strike,    // 着地叩きつけ
		HoldDown,  // 叩きつけ余韻（深い前傾を一瞬維持）
		Recovery,  // 正位置へ戻る
		GroundedPause, // 復帰後、近接攻撃の猶予として地上で停止
		Finished,  // 攻撃終了
	};
	Phase phase_ = Phase::Idle;

	/// ===状態=== ///
	struct State {
		float phaseTimer = 0.0f;    // 現フェーズの経過時間
		Quaternion rotation{};    // 攻撃中の回転
		Vector3 weaponPosition{}; // 攻撃中の武器位置オフセット
	};
	State state_{};

	// 位置
	Vector3 startPosition_{};   // 上昇開始位置
	Vector3 risePosition_{};    // 落下開始位置
	Vector3 targetPosition_{};  // 攻撃開始時に記録した着地点

	// 回転
	Quaternion startRotation_{}; // 攻撃開始時の基底回転

	// 攻撃終了フラグ
	bool isFinished_ = false;
	BossDangerArea impactArea_;

private: ///===メンバ関数===///
	/// <summary>
	/// ダイブ開始時の位置と姿勢を保存し、上昇フェーズに入る。
	/// </summary>
	void StartAttack();

	/// <summary>
	/// 上昇・落下・着地攻撃・姿勢の復帰をフェーズごとに進める。
	/// </summary>
	void UpdateAttack();

	/// <summary>
	/// ボスを震わせながら上昇させ、頂点で落下へ切り替える。
	/// </summary>
	void UpdateRise();

	/// <summary>
	/// 目標地点へ降下させ、着地の演出と次のフェーズへの切り替えを行う。
	/// </summary>
	void UpdateFall();

	/// <summary>
	/// 着地時の前傾と武器位置を更新する。
	/// </summary>
	void UpdateStrike();

	/// <summary>
	/// 着地攻撃を終えた位置と姿勢を保つ。
	/// </summary>
	void UpdateHoldDown();

	/// <summary>
	/// 前傾した姿勢と武器位置を攻撃前の状態へ戻す。
	/// </summary>
	void UpdateRecovery();

	/// <summary>
	/// 空中戦のダイブ後、設定時間だけ地上で停止して近接攻撃の機会を作る。
	/// </summary>
	void UpdateGroundedPause();
};
