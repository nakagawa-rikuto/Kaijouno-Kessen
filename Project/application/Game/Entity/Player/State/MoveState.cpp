#include "MoveState.h"
// Service
#include "Service/Input.h"
#include "Service/Particle.h"
// Player
#include "application/Game/Entity/Player/Player.h"
#include "Engine/Camera/FollowCamera.h"
// GroundOcean
#include <application/Game/Object/GameGround/GroundOcean.h>
// State
#include "RootState.h"
#include "DodgeState.h"
// Math
#include "Math/sMath.h"
// C++
#include <algorithm>

///-------------------------------------------/// 
/// 開始時に呼び出す
///-------------------------------------------///
void MoveState::Enter(Player* player, MiiEngine::CameraCommon* camera) {
	// 引数の取得
	player_ = player;
	camera_ = camera;

	// 状態の初期化
	state_.direction = { 0.0f, 0.0f, 0.0f };
	state_.velocity = { 0.0f, 0.0f, 0.0f };
	state_.rotation = player_->GetTransform().rotate;

	// アニメーションの設定
	player_->PlayAnimation("Run", true);
}

///-------------------------------------------/// 
/// 更新時に呼び出す
///-------------------------------------------///
void MoveState::Update() {

	/// ===カメラの回転処理=== ///
	CameraRotation();

	/// ===移動処理=== ///
	Move();

	/// ===Stateの変更=== ///
	// 攻撃ボタンが押されたら攻撃状態へ
	if (player_->TryStartAttack()) {
		return;
	}

	// Aボタンが押されたら回避状態へ
	if (Service::Input::TriggerButton(0, ControllerButtonType::A) || Service::Input::TriggerKey(DIK_SPACE)) {
		// DodgeStateへ移行
		if (player_->CanDodge()) {
			player_->ChangState(std::make_unique<DodgeState>(Normalize(state_.direction)));
		}

		// 移動が無ければ通常状態へ
	} else if (std::abs(player_->GetVelocity().x) <= 0.01f && std::abs(player_->GetVelocity().z) <= 0.01f) {
		// RootStateへ移行
		player_->ChangState(std::make_unique<RootState>());
	}
}

///-------------------------------------------/// 
/// 終了時に呼び出す
///-------------------------------------------///
void MoveState::Finalize() {
	// カメラのスティック入力をリセット
	if (auto* followCamera = dynamic_cast<MiiEngine::FollowCamera*>(camera_)) {
		followCamera->SetStick({ 0.0f, 0.0f });
	}

	StopMovementSplash();
	PlayerState::Finalize();
}

///-------------------------------------------/// 
/// 地上を移動している間は足元の水しぶきと波紋を出し続ける
///-------------------------------------------///
void MoveState::UpdateMovementSplash(const Vector3& previousPosition) {
	auto* groundOcean = player_->GetGroundOcean();
	Vector3 position = player_->GetTransform().translate;
	const Vector3 displacement = position - previousPosition;
	if (!groundOcean || !player_->GetIsGrounded() ||
		displacement.x * displacement.x + displacement.z * displacement.z < 0.000001f) {
		StopMovementSplash();
		return;
	}

	position.y = player_->GetGroundYPos();

	constexpr float kRippleInterval = 0.1f;
	constexpr float kRippleRadius = 0.5f;
	constexpr float kRippleStrength = 0.5f;
	rippleCooldown_ -= player_->GetDeltaTime();
	if (rippleCooldown_ <= 0.0f) {
		groundOcean->AddRipple(position, kRippleRadius, kRippleStrength);
		rippleCooldown_ = kRippleInterval;
	}

	const Vector3 particlePosition = position + Vector3{ 0.0f, 0.1f, 0.0f };
	if (const auto particle = moveParticle_.lock()) {
		particle->SetEmitterPosition(particlePosition);
	} else {
		moveParticle_ = Service::Particle::Emit("PlayerMove", particlePosition, { 1.0f, 1.0f, 1.0f });
	}
}

void MoveState::StopMovementSplash() {
	if (const auto particle = moveParticle_.lock()) {
		particle->Stop();
	}
	moveParticle_.reset();
	rippleCooldown_ = 0.0f;
}

///-------------------------------------------/// 
/// 移動処理
///-------------------------------------------///
void MoveState::Move() {
	/// ===デバイス情報の取得=== ///
	Vector2 inputValue = player_->GetLeftStickValue();
	if (Service::Input::GetActiveDevice() != DeviceType::Controller) {
		inputValue = player_->GetKeybordValue();
	}
	
	/// ===入力の有無による処理=== ///
	const float deadZone = 0.05f; // デッドゾーンの閾値
	if (std::abs(inputValue.x) > deadZone || std::abs(inputValue.y) > deadZone) {
		// 入力がある場合のみ動きを適用
		ApplyMovement(inputValue);

	} else {
		// 入力がない場合は減速処理を適用
		PlayerState::ApplyDeceleration(player_->GetParameters().move.deceleration);
	}
	
}

///-------------------------------------------/// 
/// 動きを適用します。
///-------------------------------------------///
void MoveState::ApplyMovement(const Vector2& input) {
	/// ===移動処理=== ///
	Vector3 localDirection = { input.x, 0.0f, input.y };
	float cameraYaw = Math::GetYAngle(camera_->GetRotate());
	Quaternion cameraYawRotation = Math::MakeRotateAxisAngle({ 0.0f, 1.0f, 0.0f }, cameraYaw);
	state_.direction = Math::RotateVector(localDirection, cameraYawRotation);
	state_.direction.y = 0.0f;
	state_.velocity = state_.direction * player_->GetParameters().move.speed;

	// 回転
	if (Length(state_.direction) > 0.0f) {
		// 現在のYaw角
		float currentYaw = Math::GetYAngle(state_.rotation);
		// 目標のYaw角
		float targetYaw = std::atan2(state_.direction.x, state_.direction.z);
		// 差分を [-π, π] に正規化
		float diff = Math::NormalizeAngle(targetYaw - currentYaw);
		// イージング補間
		float easedYaw = currentYaw + diff * (player_->GetDeltaTime() * 10.0f);
		// Quaternionに再変換
		state_.rotation = Math::MakeRotateAxisAngle({ 0, 1, 0 }, easedYaw);
	} else {
		// 入力がない場合は現在の回転を維持
		state_.rotation = player_->GetTransform().rotate;
	}

	// 結果を反映
	state_.velocity.y = player_->GetVelocity().y; // 現在のY軸の速度を維持
	player_->SetVelocity(state_.velocity);
	player_->SetRotate(state_.rotation);
}

///-------------------------------------------/// 
/// カメラの回転処理
///-------------------------------------------///
void MoveState::CameraRotation() {
	/// ===デバイス情報の取得=== ///
	Vector2 inputValue = player_->GetRightStickValue();
	if (Service::Input::GetActiveDevice() != DeviceType::Controller) {
		inputValue = player_->GetMouseValue();
		
		if (std::abs(inputValue.x) > 0.0f || std::abs(inputValue.y) > 0.0f) {
			inputValue = {inputValue.x, inputValue.y};
		}
	}

	// / カメラの回転を適用
	ApplyCameraRotation(inputValue);
}

///-------------------------------------------/// 
/// カメラの回転を適用。
///-------------------------------------------///
void MoveState::ApplyCameraRotation(const Vector2& input) {
	// カメラを取得
	if (auto* followCamera = dynamic_cast<MiiEngine::FollowCamera*>(camera_)) {
		// カメラの回転を適用
		followCamera->SetStick(input);

		// 移動中はカメラのYaw差分をプレイヤーにも適用する。
		if (std::abs(input.x) > 0.0f) {
			const float currentYaw = Math::GetYAngle(player_->GetTransform().rotate);
			player_->SetRotate(Math::MakeRotateAxisAngle({ 0.0f, 1.0f, 0.0f }, currentYaw + input.x * 0.05f));
		}
	}
}
