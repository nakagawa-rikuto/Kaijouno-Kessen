#include "RootState.h"
// Service
#include "Service/Input.h"
// Player, Camera
#include "application/Game/Entity/Player/Player.h"
#include "Engine/Camera/FollowCamera.h"
// State
#include "MoveState.h"
#include "DodgeState.h"
#include "AttackState.h"

///-------------------------------------------/// 
/// 開始時に呼び出す
///-------------------------------------------///
void RootState::Enter(Player* player, MiiEngine::CameraCommon* camera) {
	// 引数の取得
	player_ = player;
	camera_ = camera;

	// アニメーションの設定
	player_->PlayAnimation("Root", true);
}

///-------------------------------------------/// 
/// 更新時に呼び出す
///-------------------------------------------///
void RootState::Update() {

	/// ===左スティックの取得=== ///
	Vector2 leftStick = player_->GetLeftStickValue();
	Vector2 keybordInput = player_->GetKeybordValue();

	// RootStateではカメラのみ回転し、Playerの回転は変更しない。
	Vector2 cameraInput = player_->GetRightStickValue();
	if (std::abs(cameraInput.x) <= 0.2f) cameraInput.x = 0.0f;
	if (std::abs(cameraInput.y) <= 0.2f) cameraInput.y = 0.0f;
	if (cameraInput.x == 0.0f && cameraInput.y == 0.0f) {
		Vector2 mouseInput = player_->GetMouseValue();
		if (std::abs(mouseInput.x) > 0.2f || std::abs(mouseInput.y) > 0.2f) {
			// マウスはフレーム移動量なのでスティックより低い感度にする。
			cameraInput = { mouseInput.x * 0.003f / 0.05f, -mouseInput.y * 0.003f / 0.05f };
		}
	}
	if (auto* followCamera = dynamic_cast<MiiEngine::FollowCamera*>(camera_)) {
		followCamera->SetStick(cameraInput);
	}

	/// ===死亡していなければ=== ///
	if (!player_->GetIsDead()) {
		/// ===Stateの変更=== ///
		// 攻撃ボタンが押されたら攻撃状態へ
		if (Service::Input::TriggerButton(0, ControllerButtonType::X) || Service::Input::TriggerMouse(MouseButtonType::Left)) {
			// 攻撃状態へ移行
			player_->ChangState(std::make_unique<AttackState>());

			// RBボタンが押されたら遠距離攻撃へ
		} else if (Service::Input::TriggerButton(0, ControllerButtonType::RB) || Service::Input::TriggerMouse(MouseButtonType::Right)) {

			// Aボタンが押されたら回避状態へ
		} else if (Service::Input::TriggerButton(0, ControllerButtonType::A) || Service::Input::TriggerKey(DIK_SPACE)) {
			// 回避行動へ移動
			player_->ChangState(std::make_unique<DodgeState>(Normalize(player_->GetVelocity())));

			// 移動が有れば
		} else if (std::abs(leftStick.x) > 0.1f || std::abs(leftStick.y) > 0.1f || std::abs(keybordInput.x) > 0.0f || std::abs(keybordInput.y) > 0.0f) {
			// 移動状態へ移行
			player_->ChangState(std::make_unique<MoveState>());

		}
	}
}

///-------------------------------------------/// 
/// 終了時に呼びだす
///-------------------------------------------///
void RootState::Finalize() {
	if (auto* followCamera = dynamic_cast<MiiEngine::FollowCamera*>(camera_)) {
		followCamera->SetStick({ 0.0f, 0.0f });
	}
	PlayerState::Finalize();
}
