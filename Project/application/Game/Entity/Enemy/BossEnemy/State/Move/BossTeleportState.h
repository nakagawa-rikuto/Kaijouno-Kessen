#pragma once
/// ===Include=== ///
#include <application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h>
// C++
#include <Math/Vector3.h>
#include <Math/Quaternion.h>
#include <random>

/// ===前方宣言=== ///
namespace MiiEngine {
	class ParticleGroup;
}

///=====================================================///
/// TeleportState
///=====================================================///
class BossTeleportState : public BossState {
public:
	/// <summary>
	/// テレポートの距離範囲を保存し、行き先抽選用の乱数を初期化する。
	/// </summary>
	BossTeleportState(const float minRange, const float maxRange);

	/// <summary>
	/// テレポートステートを破棄する。
	/// </summary>
	~BossTeleportState() override = default;

	/// <summary>
	/// テレポートの設定を取得し、演出中の当たり判定を無効にする。
	/// </summary>
	/// <param name="enemy">処理対象の MobEnemy オブジェクトへのポインタ。ステートへ入る対象となる敵を指す</param>
	void Enter(BossEnemy* enemy) override;

	/// <summary>
	/// 移動・回転・透明度をボスに反映し、演出終了後の行動を決める。
	/// </summary>
	void Update() override;

	/// <summary>
	/// ボスのコライダーを再登録してテレポートを終了する。
	/// </summary>
	void Finalize() override;

private:
	/// ===フェーズ=== ///
	enum class Phase {
		None,     // 演出なし
		SpinOut,  // その場でEaseIn回転しながら透明化（移動なし）
		Warp,     // 完全透明のまま NextPosition へ座標をワープ（1フレーム）
		SpinIn,   // NextPosition でEaseOut回転しながら不透明化（移動なし）
	};
	Phase phase_ = Phase::None;

	/// ===状態=== ///
	struct State {
		float phaseTimer = 0.0f;	 // フェーズ内の経過時間
		float colorAlpha = 1.0f;	 // 透明度
		int teleportCount = 0;		 // テレポート回数
		Vector3 position{};			 // 現在の座標
		Quaternion rotate{};         // スピン込みの現在の回転
		Vector3 velocity{};			 // 移動ベクトル
	};
	State state_{};

	// 開始時の回転
	Quaternion startRotation_{};

	// ワープ時の座標
	Vector3 startPosition_{}; // ワープ元座標
	Vector3 nextPosition_{};  // ワープ先座標

	/// ===ランダムエンジン=== ///
	std::mt19937 randomEngine_;

	// テレポートの距離範囲
	float minRange_ = 0.0f; // 最小距離
	float maxRange_ = 0.0f; // 最大距離

	// テレポートエフェクトのパーティクル
	MiiEngine::ParticleGroup* teleportParticle_ = nullptr;

	// 最大テレポート回数
	const int kMaxTeleportCount_ = 1;

	// 終了フラグ
	bool isFinished_ = false;

private:
	/// <summary>
	/// フェーズと演出の値を初期化し、移動先を決める。
	/// </summary>
	void StartTeleport();

	/// <summary>
	/// 現在位置を基準に、指定距離の範囲内から移動先を抽選する。
	/// </summary>
	/// <param name="minRange">最小範囲。</param>
	/// <param name="maxRange">最大範囲。</param>
	/// <param name="currentPosition">現在の位置。</param>
	/// <returns>次の位置を表すVector3。</returns>
	Vector3 SetNextPosition(float minRange, float maxRange, const Vector3& currentPosition);

	/// <summary>
	/// 消失・移動・出現の各フェーズを進める。
	/// </summary>
	void UpdateTeleport();

	/// <summary>
	/// 現在地でボスを回転させながら透明にする。
	/// </summary>
	void UpdateSpinOut();

	/// <summary>
	/// 透明な状態のまま、決めた移動先へボスを移動させる。
	/// </summary>
	void UpdateWarp();

	/// <summary>
	/// 移動先でボスを回転させながら再表示する。
	/// </summary>
	void UpdateSpinIn();
};
