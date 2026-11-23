#pragma once
/// ===Include=== ///
#include <application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h>
#include <Math/Vector3.h>
#include <Math/Quaternion.h>
#include <application/Game/Entity/Enemy/BossEnemy/Range/BossDangerArea.h>

///=====================================================/// 
/// BossDiveAttackState
/// 攻撃開始時のPlayer位置を記録し、震えてからそこへ落下する
/// 急降下攻撃の状態を表すクラス
///=====================================================///
class BossDiveAttackState : public BossState {
public:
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
	void Draw(MiiEngine::BlendMode mode) override;

	/// <summary>
	/// 終了処理
	/// </summary>
	void Finalize() override;

private:

	/// ===フェーズ=== ///
	enum class Phase {
		Idle,      // 非アクティブ（待機）
		Shake,     // 落下前に震えて予告する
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
		Vector3 velocity{};       // 攻撃中の移動速度
		Vector3 position{};       // 攻撃中のワールド座標位置
		Quaternion rotation{};    // 攻撃中の回転
		Vector3 weaponPosition{}; // 攻撃中の武器位置オフセット
	};
	State state_{};

	// 位置
	Vector3 startPosition_{};   // 震えを始めた時の空中位置
	Vector3 risePosition_{};    // 落下開始位置
	Vector3 targetPosition_{};  // 震え開始時に記録したPlayer位置

	// 回転
	Quaternion startRotation_{}; // 攻撃開始時の基底回転

	// 攻撃終了フラグ
	bool isFinished_ = false;
	bool isWarningVisible_ = false;
	bool hasHitPlayer_ = false;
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
	/// 震えを更新します。
	/// </summary>
	void UpdateShake();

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
