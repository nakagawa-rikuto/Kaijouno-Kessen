#pragma once
/// ===Include=== ///
#include "Base/PlayerState.h"
// Math
#include "Math/Vector2.h"
#include "Math/Vector3.h"
#include "Math/Quaternion.h"
#include <memory>

namespace MiiEngine {
	class ParticleGroup;
}

///=====================================================/// 
/// MoveState
///=====================================================///
class MoveState : public PlayerState{
public:

	~MoveState() override = default;

	/// <summary>
	/// ステートに入った時に呼ばれる処理
	/// </summary>
	/// <param name="player">処理対象のプレイヤーを指すポインタ。状態遷移時にプレイヤーに対する初期化や設定を行うために使用される。</param>
	/// <param name="camera">状態で使用するゲームカメラを指すポインタ。表示や視点の初期設定に使用される。</param>
	void Enter(Player* player, MiiEngine::CameraCommon* camera) override;

	/// <summary>
	/// ステート時の更新処理
	/// </summary>
	void Update() override;

	// 移動後の足元に水しぶきと波紋を出す。
	void UpdateMovementSplash(const Vector3& previousPosition);

	/// <summary>
	/// ステートの終了処理
	/// </summary>
	void Finalize() override;	

private:
	/// ===状態=== ///
	struct State {
		Vector3 direction;	  // 移動方向
		Vector3 velocity;	  // 速度
		Quaternion rotation;  // 回転
	};
	State state_{}; // 現在の状態

	std::weak_ptr<MiiEngine::ParticleGroup> moveParticle_;
	float rippleCooldown_ = 0.0f;

private:
	void StopMovementSplash();

	/// <summary>
	/// 移動処理
	/// </summary>
	void Move();

	/// <summary>
	/// 動きを適用します。
	/// </summary>
	/// <param name="input">入力を表す2Dベクトル。</param>
	void ApplyMovement(const Vector2& input);

	/// <summary>
	/// カメラの回転処理
	/// </summary>
	void CameraRotation();

	/// <summary>
	/// カメラの回転を適用。
	/// </summary>
	/// <param name="input"></param>
	void ApplyCameraRotation(const Vector2& input);
};

