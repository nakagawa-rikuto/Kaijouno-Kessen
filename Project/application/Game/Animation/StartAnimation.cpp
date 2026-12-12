///===Include===///
// 対応するヘッダー
#include "StartAnimation.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// Camera
#include "Engine/Camera/FollowCamera.h"
// Service
#include "Service/DeltaTime.h"
// Math
#include "Math/sMath.h"
#include "Math/EasingMath.h"
// c++
#include <algorithm>
#include <functional>

///-------------------------------------------///
/// デストラクタ
///-------------------------------------------///
StartAnimation::~StartAnimation() {
	player_ = nullptr;
	camera_ = nullptr;
}

///-------------------------------------------///
/// 初期化
///-------------------------------------------///
void StartAnimation::Initialize(Player* player, MiiEngine::FollowCamera* camera) {
	player_ = player;
	camera_ = camera;

	// 開始：SetUpCameraで設定された俯瞰ポーズ
	cameraRotInfo_.cameraStartPos = camera_->GetTranslate();
	cameraRotInfo_.cameraStartRot = camera_->GetRotate();

	// 終了：三人称視点の初期回転
	cameraRotInfo_.cameraEndRot = Math::IdentityQuaternion(); 
	Vector3 orbitOffset = Math::RotateVector(camera_->GetOrbitingOffset(), cameraRotInfo_.cameraEndRot);
	cameraRotInfo_.cameraEndPos = player_->GetTransform().translate + orbitOffset;

	cameraRotInfo_.rotationDuration = 1.5f;
	cameraRotInfo_.rotationStartTime = 1.5f;

	// 演出中はカメラの追従を止める
	camera_->SetFollowEnabled(false);
}

///-------------------------------------------///
/// 更新
///-------------------------------------------///
void StartAnimation::Update() {
	// 早期リターン
	if (isCompleted_ && !player_ && !camera_) return;

	/// ===デルタタイム取得=== ///
	kDeltaTime_ = Service::DeltaTime::GetDeltaTime();

	/// ===タイマーを進める=== ///
	timer_ += kDeltaTime_;

	/// ===フェーズ管理=== ///
	if (timer_ < cameraRotInfo_.rotationStartTime) {
		currentPhase_ = AnimationPhase::Falling;

		//UpdateFalling();
	} else if (timer_ < cameraRotInfo_.rotationStartTime + cameraRotInfo_.rotationDuration) {
		currentPhase_ = AnimationPhase::CameraRotation;
		UpdateCameraRotation();
	} else if (timer_ < totalDuration_) {
		currentPhase_ = AnimationPhase::FinalSetup;
	} else {
		// 終了ポーズに確定させ、三人称視点の追従を再開
		camera_->SetTranslate(cameraRotInfo_.cameraEndPos);
		camera_->SetRotate(cameraRotInfo_.cameraEndRot);
		camera_->SetFollowEnabled(true);
		isCompleted_ = true;
	}
}

///-------------------------------------------///
/// 描画
///-------------------------------------------///
void StartAnimation::Draw() {}

///-------------------------------------------///
/// プレイヤー降下アニメーション
///-------------------------------------------///
void StartAnimation::UpdateFalling() {

	// 正規化された時間（0.0 ~ 1.0）
	float t = timer_ / fallInfo_.FallingDuration;
	t = std::clamp(t, 0.0f, 1.0f);

	// イージング適用
	float easedT = Easing::EaseOutBounce(t);

	// 補間してプレイヤーの位置を更新
	Vector3 currentPos = Math::Lerp(fallInfo_.playerStartPos, fallInfo_.playerEndPos, easedT);
	player_->SetTranslate(currentPos);
}

///-------------------------------------------///
/// カメラ回転アニメーション
///-------------------------------------------///
void StartAnimation::UpdateCameraRotation() {

	float rotationTime = timer_ - cameraRotInfo_.rotationStartTime;
	float t = std::clamp(rotationTime / cameraRotInfo_.rotationDuration, 0.0f, 1.0f);

	// イージング適用
	float easedT = Easing::EaseInOutCubic(t);

	// 位置・回転の補間
	Vector3 currentPos = Math::Lerp(cameraRotInfo_.cameraStartPos, cameraRotInfo_.cameraEndPos, easedT);
	Quaternion currentRot = Math::SLerp(cameraRotInfo_.cameraStartRot, cameraRotInfo_.cameraEndRot, easedT);

	camera_->SetTranslate(currentPos);
	camera_->SetRotate(currentRot);
}