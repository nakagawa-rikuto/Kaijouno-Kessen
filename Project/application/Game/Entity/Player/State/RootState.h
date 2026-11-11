#pragma once
/// ===Include=== ///
#include "Base/PlayerState.h"

///=====================================================/// 
/// プレイヤーの通常状態のステート
///=====================================================///
class RootState : public PlayerState {
public:

	~RootState() override = default;

	/// <summary>
	/// ステートに入った時に呼ばれる処理
	/// </summary>
	/// <param name="player">処理対象の Player オブジェクトへのポインタ。</param>
	/// <param name="camera">使用する MiiEngine::CameraCommon オブジェクトへのポインタ。</param>
	void Enter(Player* player, MiiEngine::CameraCommon* camera) override;

	/// <summary>
	/// ステート時の更新処理
	/// </summary>
	void Update() override;

	/// <summary>
	/// ステートの終了処理
	/// </summary>
	void Finalize() override;

private:

	/// <summary>
	/// カメラの回転を適用
	/// </summary>
	void ApplyCameraRotation();
};

