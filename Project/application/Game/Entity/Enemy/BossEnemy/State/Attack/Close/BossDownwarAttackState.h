#pragma once
///===Include===///
// ゲーム
#include <application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h>
// 数学
#include "Math/Vector3.h"
#include "Math/Quaternion.h"

///=====================================================///
/// DownwarAttackState
/// 叩きつけ攻撃の状態を表すクラス
///=====================================================///
class BossDownwarAttackState : public BossState {
public:
	/// <summary>
	/// 振り下ろし攻撃ステートを破棄する。
	/// </summary>
	~BossDownwarAttackState() override = default;

	/// <summary>
	/// ボスを停止させ、武器を有効にして振り下ろしを開始する。
	/// </summary>
	/// <param name="enemy">状態に入るボスエネミーへのポインタ。</param>
	void Enter(BossEnemy* enemy) override;

	/// <summary>
	/// タイマーと攻撃フェーズを進め、移動・回転・武器の位置に反映する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 武器を無効化し、振り下ろし攻撃のクールダウンを設定する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ変数===///
	/// ===フェーズ=== ///
	enum class Phase {
		Idle,       // 非アクティブ
		WindUp,     // 予備動作
		Strike,     // 攻撃
		HoldDown,   // 余韻
		Recovery,   // 回復
		Finished,   // 攻撃終了
	};
	Phase phase_ = Phase::Idle;

	/// ===現在の状態=== ///
	struct State {
		float phaseTimer = 0.0f;  // フェーズの経過時間
		Vector3 velocity{};       // 攻撃中の移動速度
		Quaternion rotation{};    // 攻撃中の回転
		Vector3 weaponPosition{}; // 攻撃中の武器位置オフセット
	};
	State state_{};

	// 攻撃開始時のBoss基底回転
	Quaternion startRotation{};

	// 攻撃終了フラグ
	bool isFinished_ = false;
	bool strikeHitboxActive_ = false;

private: ///===メンバ関数===///
	/// <summary>
	/// 開始時のボスの回転を保存し、振り下ろしの溜めに入る。
	/// </summary>
	/// <param name="rotate">攻撃の回転</param>
	void StartAttack(const Quaternion& rotate);

	/// <summary>
	/// 現在フェーズの経過時間を進める。
	/// </summary>
	void UpdateTimer();

	/// <summary>
	/// 溜め・振り下ろし・姿勢の維持・復帰をフェーズごとに進める。
	/// </summary>
	void UpdateAttack();

	/// <summary>
	/// ボスと武器を振り下ろし前の溜め姿勢へ補間する。
	/// </summary>
	void UpdateWindUp();

	/// <summary>
	/// 武器を振り下ろしながら踏み込み、水しぶきと次のフェーズを処理する。
	/// </summary>
	void UpdateStrike();

	/// <summary>
	/// 振り下ろし後の姿勢を適用し、復帰へ進む。
	/// </summary>
	void UpdateHoldDown();

	/// <summary>
	/// ボスと武器を通常の姿勢へ戻して攻撃を終える。
	/// </summary>
	void UpdateRecovery();
};
