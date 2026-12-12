#pragma once
///===Include===///
// 関連ヘッダー
#include "Base/PlayerState.h"
// Math
#include "Math/Vector2.h"
#include "Math/Vector3.h"
#include "Math/Quaternion.h"
// C++ 標準ライブラリ
#include <memory>

namespace MiiEngine {
	class ParticleGroup;
}

///=====================================================///
/// MoveState
///=====================================================///
class MoveState : public PlayerState{
public:
	/// <summary>
	/// 移動ステートを破棄する。
	/// </summary>
	~MoveState() override = default;

	/// <summary>
	/// 移動ステートの状態を初期化し、移動アニメーションを再生する。
	/// </summary>
	/// <param name="player">処理対象のプレイヤーを指すポインタ。状態遷移時にプレイヤーに対する初期化や設定を行うために使用される。</param>
	/// <param name="camera">状態で使用するゲームカメラを指すポインタ。表示や視点の初期設定に使用される。</param>
	void Enter(Player* player, MiiEngine::CameraCommon* camera) override;

	/// <summary>
	/// 攻撃・回避への遷移を確認し、移動とカメラ操作を処理する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 接地中の移動に応じて波紋を作り、水しぶきの発生位置を更新する。
	/// </summary>
	void UpdateMovementSplash(const Vector3& previousPosition);

	/// <summary>
	/// 移動中の水しぶきを止め、カメラ入力とステートの参照を解除する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ変数===///
	/// ===状態=== ///
	struct State {
		Vector3 direction;	  // 移動方向
		Vector3 velocity;	  // 速度
		Quaternion rotation;  // 回転
	};
	State state_{}; // 現在の状態

	std::weak_ptr<MiiEngine::ParticleGroup> moveParticle_;
	float rippleCooldown_ = 0.0f;
	float footstepCooldown_ = 0.0f;

private: ///===メンバ関数===///
	/// <summary>
	/// 移動中の水しぶきを停止し、発生の間隔をリセットする。
	/// </summary>
	void StopMovementSplash();

	/// <summary>
	/// デバイス別の移動入力を取得し、移動または減速を実行する。
	/// </summary>
	void Move();

	/// <summary>
	/// カメラの向きを基準に移動方向を求め、速度とプレイヤーの回転を更新する。
	/// </summary>
	/// <param name="input">入力を表す2Dベクトル。</param>
	void ApplyMovement(const Vector2& input);

	/// <summary>
	/// デバイスに応じてカメラの回転入力を組み立てる。
	/// </summary>
	void CameraRotation();

	/// <summary>
	/// 追従カメラに入力を送り、移動中の向きにヨーの差分を反映する。
	/// </summary>
	/// <param name="input"></param>
	void ApplyCameraRotation(const Vector2& input);
};
