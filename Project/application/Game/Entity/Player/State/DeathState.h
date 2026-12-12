#pragma once
///===Include===///
// 関連ヘッダー
#include "Base/PlayerState.h"
// Math
#include "Math/Vector3.h"

///=====================================================///
/// DeathState
/// 死亡時のステート
///=====================================================///
class DeathState : public PlayerState {
public:
	/// <summary>
	/// 死亡ステートを破棄する。
	/// </summary>
	~DeathState() = default;

	/// <summary>
	/// プレイヤーとカメラを参照し、死亡ステートを開始する。
	/// </summary>
	/// <param name="player">処理対象のプレイヤーを指すポインタ。状態遷移時にプレイヤーに対する初期化や設定を行うために使用される。</param>
	/// <param name="camera">状態で使用するゲームカメラを指すポインタ。表示や視点の初期設定に使用される。</param>
	void Enter(Player* player, MiiEngine::CameraCommon* camera) override;

	/// <summary>
	/// 死亡後の水平移動を徐々に減速させる。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 死亡ステートが保持するプレイヤーとカメラへの参照を解除する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ変数===///
	// 減速率
	float decelerationRate_ = 0.7f;
};
