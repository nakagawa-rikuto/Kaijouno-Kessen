#pragma once
///===Include===///
// 関連ヘッダー
#include "Base/PlayerState.h"
// Math
#include "Math/Vector3.h"

///=====================================================///
/// HitReactionState
///=====================================================///
class HitReactionState : public PlayerState {
public:
	/// <summary>
	/// 被弾によるノックバック方向を保存する。
	/// </summary>
	HitReactionState(const Vector3& direction);

	/// <summary>
	/// 被弾ステートを破棄する。
	/// </summary>
	~HitReactionState() override = default;

	/// <summary>
	/// 被弾ノックバックを開始し、足元に波紋を出す。
	/// </summary>
	/// <param name="player">処理対象のプレイヤーを指すポインタ。状態遷移時にプレイヤーに対する初期化や設定を行うために使用される。</param>
	/// <param name="camera">状態で使用するゲームカメラを指すポインタ。表示や視点の初期設定に使用される。</param>
	void Enter(Player* player, MiiEngine::CameraCommon* camera) override;

	/// <summary>
	/// ノックバックを減速させ、停止したら待機ステートへ戻る。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 被弾ステートが保持するプレイヤーとカメラへの参照を解除する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ変数===///
	/// ===状態=== ///
	struct State {
		Vector3 knockbackDirection; // ノックバックの方向
		Vector3 velocity; // ノックバックの速度
	};
	State state_{};

private: ///===メンバ関数===///
	/// <summary>
	/// 被弾方向を水平面で正規化し、ノックバック速度を設定する。
	/// </summary>
	void StartHitReaction();
};
