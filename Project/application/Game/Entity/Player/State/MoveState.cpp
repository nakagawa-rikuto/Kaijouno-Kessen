///===Include===///
// 対応するヘッダー
#include "MoveState.h"
// サービス
#include "Service/Audio.h"
// Service
#include "Service/Input.h"
#include "Service/Particle.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// エンジン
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
/// 移動ステートの状態を初期化し、移動アニメーションを再生する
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
/// 攻撃・回避への遷移を確認し、移動とカメラ操作を処理する
///-------------------------------------------///
void MoveState::Update() {
	// カメラの回転処理
	CameraRotation();

	// 入力をカメラのヨーで回し、ワールド座標での移動方向と速度を求める。
	Move();

	// Stateの変更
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
/// 移動中の水しぶきを止め、カメラ入力とステートの参照を解除する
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
/// 接地中の移動に応じて波紋を作り、水しぶきの発生位置を更新する
///-------------------------------------------///
void MoveState::UpdateMovementSplash(const Vector3& previousPosition) {
	// 水面上で接地し、水平に移動した場合に水の演出を更新する。
	auto* groundOcean = player_->GetGroundOcean();
	Vector3 position = player_->GetTransform().translate;
	const Vector3 displacement = position - previousPosition;
	if (!groundOcean || !player_->GetIsGrounded() ||
		displacement.x * displacement.x + displacement.z * displacement.z < 0.000001f) {
		StopMovementSplash();
		return;
	}

	position.y = player_->GetGroundYPos();

	footstepCooldown_ -= player_->GetDeltaTime();
	if (footstepCooldown_ <= 0.0f) {
		Service::Audio::StartSound("PlayerWaterStep");
		footstepCooldown_ = 0.31f;
	}

	// 発生間隔ごとに足元へ波紋を追加する。
	constexpr float kRippleInterval = 0.1f;
	constexpr float kRippleRadius = 0.5f;
	constexpr float kRippleStrength = 1.0f;
	rippleCooldown_ -= player_->GetDeltaTime();
	if (rippleCooldown_ <= 0.0f) {
		groundOcean->AddRipple(position, kRippleRadius, kRippleStrength);
		rippleCooldown_ = kRippleInterval;
	}

	// 水しぶきが出ていれば発生位置を移し、なければ新しく生成する。
	const Vector3 particlePosition = position + Vector3{ 0.0f, 0.5f, 0.0f };
	if (const auto particle = moveParticle_.lock()) {
		particle->SetEmitterPosition(particlePosition);
	} else {
		moveParticle_ = Service::Particle::Emit("PlayerMove", particlePosition, { 1.0f, 1.0f, 1.0f });
	}
}

///-------------------------------------------///
/// 移動中の水しぶきを停止し、発生の間隔をリセットする
///-------------------------------------------///
void MoveState::StopMovementSplash() {
	if (const auto particle = moveParticle_.lock()) {
		particle->Stop();
	}
	moveParticle_.reset();
	rippleCooldown_ = 0.0f;
	footstepCooldown_ = 0.0f;
}

///-------------------------------------------///
/// デバイス別の移動入力を取得し、移動または減速を実行する
///-------------------------------------------///
void MoveState::Move() {
	// デバイス情報の取得
	Vector2 inputValue = player_->GetLeftStickValue();
	if (Service::Input::GetActiveDevice() != DeviceType::Controller) {
		inputValue = player_->GetKeybordValue();
	}

	// 入力の有無による処理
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
/// カメラの向きを基準に移動方向を求め、速度とプレイヤーの回転を更新する
///-------------------------------------------///
void MoveState::ApplyMovement(const Vector2& input) {
	// 移動処理
	Vector3 localDirection = { input.x, 0.0f, input.y };
	float cameraYaw = Math::GetYAngle(camera_->GetRotate());
	Quaternion cameraYawRotation = Math::MakeRotateAxisAngle({ 0.0f, 1.0f, 0.0f }, cameraYaw);
	state_.direction = Math::RotateVector(localDirection, cameraYawRotation);
	state_.direction.y = 0.0f;
	state_.velocity = state_.direction * player_->GetParameters().move.speed;

	// 回転の最短方向を求め、移動方向に向くよう姿勢を補間する。
	if (Length(state_.direction) > 0.0f) {
		float currentYaw = Math::GetYAngle(state_.rotation);
		float targetYaw = std::atan2(state_.direction.x, state_.direction.z);
		float diff = Math::NormalizeAngle(targetYaw - currentYaw);
		float easedYaw = currentYaw + diff * (player_->GetDeltaTime() * 10.0f);
		state_.rotation = Math::MakeRotateAxisAngle({ 0, 1, 0 }, easedYaw);
	} else {
		// 入力がない場合は現在の回転を維持
		state_.rotation = player_->GetTransform().rotate;
	}

	// 上下速度を保ったまま、移動速度と回転をプレイヤーへ反映する。
	state_.velocity.y = player_->GetVelocity().y; // 現在のY軸の速度を維持
	player_->SetVelocity(state_.velocity);
	player_->SetRotate(state_.rotation);
}

///-------------------------------------------///
/// デバイスに応じてカメラの回転入力を組み立てる
///-------------------------------------------///
void MoveState::CameraRotation() {
	// デバイス情報の取得
	Vector2 inputValue = player_->GetRightStickValue();
	if (Service::Input::GetActiveDevice() != DeviceType::Controller) {
		inputValue = player_->GetMouseValue();

		if (std::abs(inputValue.x) > 0.0f || std::abs(inputValue.y) > 0.0f) {
			inputValue = {inputValue.x, inputValue.y};
		}
	}

	// カメラに回転入力を反映する。
	ApplyCameraRotation(inputValue);
}

///-------------------------------------------///
/// 追従カメラに入力を送り、移動中の向きにヨーの差分を反映する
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
