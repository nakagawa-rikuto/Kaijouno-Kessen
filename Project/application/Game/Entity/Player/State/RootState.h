#pragma once
///===Include===///
// 関連ヘッダー
#include "Base/PlayerState.h"

///=====================================================///
/// プレイヤーの通常状態のステート
///=====================================================///
class RootState : public PlayerState {
public:
	/// <summary>
	/// 待機ステートを破棄する。
	/// </summary>
	~RootState() override = default;

	/// <summary>
	/// 待機ステートを開始し、待機アニメーションを再生する。
	/// </summary>
	/// <param name="player">処理対象の Player オブジェクトへのポインタ。</param>
	/// <param name="camera">使用する MiiEngine::CameraCommon オブジェクトへのポインタ。</param>
	void Enter(Player* player, MiiEngine::CameraCommon* camera) override;

	/// <summary>
	/// 攻撃・回避・移動への遷移を確認し、待機中のカメラ操作を処理する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// カメラ入力をリセットし、待機ステートの参照を解除する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ関数===///
	/// <summary>
	/// マウスまたは右スティックの入力を追従カメラに渡す。
	/// </summary>
	void ApplyCameraRotation();
};
