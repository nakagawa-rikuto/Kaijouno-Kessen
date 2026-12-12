#pragma once
///===Include===///
// 数学
#include "Math/Vector2.h"

/// ===前方宣言=== ///
class Player;
namespace MiiEngine {
	class CameraCommon;
}

///=====================================================///
/// プレイヤーのベースステート
///=====================================================///
class PlayerState {
public:
	/// <summary>
	/// 派生ステートを基底クラスのポインターから破棄できるようにする。
	/// </summary>
	virtual ~PlayerState() = default;

	/// <summary>
	/// 行動開始時に対象のプレイヤーとカメラを受け取り、派生ステートを初期化する。
	/// </summary>
	/// <param name="player">Enter 処理の対象となる Player オブジェクトへのポインタ。</param>
	/// <param name="camera">処理時に参照または操作する CameraCommon オブジェクトへのポインタ。</param>
	virtual void Enter(Player* player, MiiEngine::CameraCommon* camera) = 0;

	/// <summary>
	/// 現在の行動をフレームごとに進める。
	/// </summary>
	virtual void Update() = 0;

	/// <summary>
	/// ステートが保持するプレイヤーとカメラへの参照を解除する。
	/// </summary>
	virtual void Finalize();

	/// <summary>
	/// XZ 方向の移動速度を徐々に減らし、小さくなった成分をゼロにする。
	/// </summary>
	/// <param name="deceleration">減速率</param>
	void ApplyDeceleration(const float& deceleration);

protected: ///===メンバ変数===///
	Player* player_ = nullptr; // Player
	MiiEngine::CameraCommon* camera_ = nullptr; // Camera

};
