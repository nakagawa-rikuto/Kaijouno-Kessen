///===Include===///
// 対応するヘッダー
#include "RootState.h"
// Service
#include "Service/Input.h"
// Player, Camera
#include "application/Game/Entity/Player/Player.h"
// エンジン
#include "Engine/Camera/FollowCamera.h"
// State
#include "MoveState.h"
#include "DodgeState.h"

///-------------------------------------------///
/// 待機ステートを開始し、待機アニメーションを再生する
///-------------------------------------------///
void RootState::Enter(Player* player, MiiEngine::CameraCommon* camera) {
	// 引数の取得
	player_ = player;
	camera_ = camera;

	// アニメーションの設定
	player_->PlayAnimation("Root", true);
}

///-------------------------------------------///
/// 攻撃・回避・移動への遷移を確認し、待機中のカメラ操作を処理する
///-------------------------------------------///
void RootState::Update() {
	// 左スティックの取得
	Vector2 leftStick = player_->GetLeftStickValue();
	Vector2 keybordInput = player_->GetKeybordValue();

	// カメラの回転
	ApplyCameraRotation();

	// 死亡していなければ
	if (!player_->GetIsDead()) {
		// Stateの変更
		// 攻撃ボタンが押されたら攻撃状態へ
		if (player_->TryStartAttack()) {
			return;
		}

		// Aボタンが押されたら回避状態へ
		if (Service::Input::TriggerButton(0, ControllerButtonType::A) || Service::Input::TriggerKey(DIK_SPACE)) {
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
/// カメラ入力をリセットし、待機ステートの参照を解除する
///-------------------------------------------///
void RootState::Finalize() {
	// カメラのスティック入力をリセット
	if (Service::Input::GetActiveDevice() == DeviceType::Controller) {
		if (auto* followCamera = dynamic_cast<MiiEngine::FollowCamera*>(camera_)) {
			followCamera->SetStick({ 0.0f, 0.0f });
		}
	}

	PlayerState::Finalize();
}

///-------------------------------------------///
/// マウスまたは右スティックの入力を追従カメラに渡す
///-------------------------------------------///
void RootState::ApplyCameraRotation() {
	// カメラの回転を取得
	Vector2 cameraInput = player_->GetRightStickValue(); // 右スティックの値を入れておく
	if (Service::Input::GetActiveDevice() != DeviceType::Controller) {
		// マウスの移動量を取得
		Vector2 mouseInput = player_->GetMouseValue();

		// マウスの移動量が一定以上であればカメラの回転を適用
		if (std::abs(mouseInput.x) > 0.0f || std::abs(mouseInput.y) > 0.0f) {
			cameraInput = { mouseInput.x, mouseInput.y }; // マウスの感度を調整
		}
	}

	// カメラの回転を適用
	if (auto* followCamera = dynamic_cast<MiiEngine::FollowCamera*>(camera_)) {
		followCamera->SetStick(cameraInput);
	}
}
