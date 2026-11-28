#pragma once
/// ===Include=== ///
#include <application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h>
#include <Math/Vector3.h>
#include <Math/Quaternion.h>
#include <application/Game/Entity/Enemy/BossEnemy/Range/BossDangerArea.h>

///=====================================================/// 
/// BossDiveAttackState
/// 攻撃開始時のPlayer位置を記録し、震えながら上昇してからそこへ落下する
/// 急降下攻撃の状態を表すクラス
///=====================================================///
class BossDiveAttackState : public BossState {
public:
	enum class Landing { Strike, GroundBattle };
	explicit BossDiveAttackState(Landing landing = Landing::Strike) : landing_(landing) {}
	~BossDiveAttackState() override = default;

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
	Landing landing_;

	/// ===フェーズ=== ///
	enum class Phase {
		Idle,      // 非アクティブ（待機）
		Rise,      // 落下前に震えながら上昇する
		Fall,      // 狙った位置へ落下する
		Strike,    // 着地叩きつけ
		HoldDown,  // 叩きつけ余韻（深い前傾を一瞬維持）
		Recovery,  // 正位置へ戻る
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

private:

	/// <summary>
	/// 攻撃開始処理
	/// </summary>
	void StartAttack();

	/// <summary>
	/// 攻撃状態を更新します。
	/// </summary>
	void UpdateAttack();

	/// <summary>
	/// 上昇と震えを更新します。
	/// </summary>
	void UpdateRise();

	/// <summary>
	/// 落下を更新します。
	/// </summary>
	void UpdateFall();

	/// <summary>
	/// ストライク情報を更新します。
	/// </summary>
	void UpdateStrike();

	/// <summary>
	/// ホールドダウン状態を更新します。
	/// </summary>
	void UpdateHoldDown();

	/// <summary>
	/// リカバリー処理を更新します。
	/// </summary>
	void UpdateRecovery();
};
