#pragma once
///===Include===///
// ゲーム
#include <application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h>
// Math
#include <Math/Vector3.h>
#include <Math/Vector4.h>

///=====================================================///
/// BossHitReactionState
/// ヒットリアクションの状態
///=====================================================///
class BossHitReactionState : public BossState {
public:
	/// <summary>
	/// 被弾によるノックバック方向を保存する。
	/// </summary>
	BossHitReactionState(const Vector3& hitDirection);

	/// <summary>
	/// 被弾リアクションステートを破棄する。
	/// </summary>
	~BossHitReactionState() override = default;

	/// <summary>
	/// 被弾時のノックバック・減速・点滅の初期値を設定する。
	/// </summary>
	/// <param name="enemy">状態に入るボスエネミーへのポインタ。</param>
	void Enter(BossEnemy* enemy) override;

	/// <summary>
	/// 被弾による移動・姿勢・色の変化を反映し、演出が終わったら移動に戻る。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 被弾ステートが保持するボスの参照を解除する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ変数===///
	/// ===状態=== ///
	struct State {
		float slowdownTimer = 0.0f;	     // 減速用タイマー
		float slowdownMultiplier = 1.0f; // 減速率の乗数
		float colorTimer = 0.0f;    // 色変化用タイマー
		float colorInterval = 0.0f; // 色変化の間隔

		Vector3 velocity = { 0.0f, 0.0f, 0.0f }; // ノックバックによる速度
	};
	State state_{};

	// ヒット方向
	Vector3 hitDirection_ = { 0.0f, 0.0f, 0.0f };

	// ヒットしたかのフラグ
	bool isHit_ = false;

	// 色変化中かのフラグ
	bool isColorChange_ = false;

private: ///===メンバ関数===///
	/// <summary>
	/// 減速と点滅の残り時間を更新し、それぞれの終了を判定する。
	/// </summary>
	/// <param name="deltaTime">デルタタイム</param>
	void UpdateTimer(const float deltaTime);

	/// <summary>
	/// 被弾で傾いたボスの姿勢を立ち姿勢へ補間する。
	/// </summary>
	void UpdateRotation();

	/// <summary>
	/// 減速の残り時間に応じて移動速度の倍率を通常値へ戻す。
	/// </summary>
	void UpdateSlowdownMultiplier();

	/// <summary>
	/// 点滅のタイマーから透明度を計算し、反映した色を返す。
	/// </summary>
	/// <param name="currentColor">更新の基となる色。参照渡しされた const Vector4 オブジェクト。</param>
	/// <returns>更新された色を表す Vector4 オブジェクト。</returns>
	Vector4 UpdateColor(const Vector4& currentColor) const;

	/// <summary>
	/// 被弾直後の押し戻し速度を設定し、その後は減速倍率を掛ける。
	/// </summary>
	void UpdateKnockBack();
};
