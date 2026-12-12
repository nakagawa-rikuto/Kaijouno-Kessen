#pragma once
///===Include===///
// ゲーム
#include <application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h>
// Math
#include <Math/Vector3.h>
#include <Math/Quaternion.h>

///=====================================================///
/// BossRotateAttackState
/// 突き攻撃の状態を表すクラス
///=====================================================///
class BossRotateAttackState : public BossState {
public:
	/// <summary>
	/// 回転攻撃ステートを破棄する。
	/// </summary>
	~BossRotateAttackState() override = default;

	/// <summary>
	/// ボスを停止させ、回転攻撃の溜めとパーティクルを開始する。
	/// </summary>
	/// <param name="enemy">状態に入るボスエネミーへのポインタ。</param>
	void Enter(BossEnemy* enemy) override;

	/// <summary>
	/// 回転攻撃を進めてボスの向きと武器位置を反映し、終了後に移動へ戻る。
	/// </summary>
	void Update() override;

	/// <summary>
	/// パーティクルと武器を停止し、回転攻撃のクールダウンを設定する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ変数===///
	/// ===フェーズ=== ///
	enum class Phase {
		Idle,       // 非アクティブ（待機）
		WindUp,     // 予備動作（体をひねってタメる）
		Strike,     // 攻撃（切り返して武器を突き出す）
		Recovery,   // 回復（-strikeAngle → 0° へゆっくり戻る）
		Finished,   // 攻撃終了
	};
	Phase phase_ = Phase::Idle; // 現在のフェーズ

	/// ===状態=== ///
	struct State {
		float phaseTimer = 0.0f;   // 現フェーズの経過時間
		Quaternion rotate{};       // 攻撃中の回転
		Vector3 weaponPosition{};    // 攻撃中の武器位置オフセット
	};
	State state_{}; // 状態

	// 攻撃フラグ
	bool isAttacking_ = false;

	// 攻撃終了フラグ
	bool isFinished_ = false;

private: ///===メンバ関数===///
	/// <summary>
	/// ボスの開始姿勢を保存し、回転攻撃の溜めを開始する。
	/// </summary>
	void StartAttack();

	/// <summary>
	/// 現在フェーズの経過時間を進める。
	/// </summary>
	void UpdateTimer();

	/// <summary>
	/// 溜め・回転攻撃・姿勢の復帰をフェーズごとに進める。
	/// </summary>
	void UpdateAttack();

	/// <summary>
	/// 溜めの時間が経過したら武器を有効化する。
	/// </summary>
	void UpdateWindUp();

	/// <summary>
	/// ボスを Y 軸回りに回転させ、武器の位置を更新する。
	/// </summary>
	void UpdateStrike();

	/// <summary>
	/// ボスの回転と武器の位置を攻撃後の姿勢へ補間する。
	/// </summary>
	void UpdateRecovery();
};
