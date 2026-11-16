#include "GameClearAnimation.h"
// Entity
#include "application/Game/Entity/Player/Player.h"
// GroundOcean
#include "application/Game/Object/GameGround/GroundOcean.h"
// Camera
#include "Engine/Camera/FollowCamera.h"
// Service
#include "Service/DeltaTime.h"
// Math
#include "Math/sMath.h"
#include "Math/EasingMath.h"
#include "Math/MatrixMath.h"
// C++
#include <algorithm>

///-------------------------------------------/// 
/// 初期化
///-------------------------------------------///
void GameClearAnimation::Initialize(Player* player, MiiEngine::FollowCamera* camera) {
	player_ = player;
	camera_ = camera;

	// プレイヤーの回転を保存
	Quaternion playerRotation = player_->GetTransform().rotate;

	/// ===カメラ回転の初期設定=== ///
	cameraInfo_.timer = 0.0f;
	// プレイヤーの前方向ベクトルを取得
	cameraInfo_.playerForward = Math::TransformNormal({ 0.0f, 0.0f, 1.0f }, Math::MakeRotateQuaternionMatrix(playerRotation));
	// 現在のOrbitingオフセットから開始し、プレイヤーへ寄る距離を目標にする。
	cameraInfo_.startOffset = camera_->GetOrbitingOffset();
	cameraInfo_.targetOffset = cameraInfo_.startOffset;
	const float startDistance = Length(cameraInfo_.startOffset);
	if (startDistance > 0.001f) {
		const float targetDistance = (std::min)(startDistance, 10.0f);
		cameraInfo_.targetOffset = cameraInfo_.startOffset * (targetDistance / startDistance);
	}
	// 追従カメラの回転を基準に、Yaw方向へ少し回り込む。
	cameraInfo_.startRotation = camera_->GetRotate();
	Quaternion orbitRotation = Math::MakeRotateAxisAngle({ 0.0f, 1.0f, 0.0f }, Math::Pi() / 3.0f);
	cameraInfo_.targetRotation = orbitRotation * cameraInfo_.startRotation;

	/// ===プレイヤー前進の初期設定=== ///
	advanceInfo_.timer = 0.0f;
	{
		// プレイヤーが向いている方向（Y成分を除いた水平方向）を取得
		Vector3 forward = cameraInfo_.playerForward;
		forward.y = 0.0f;

		// 水平成分で正規化
		float len = sqrtf(forward.x * forward.x + forward.z * forward.z);
		if (len > 0.0f) {
			forward.x /= len;
			forward.z /= len;
		}

		// プレイヤーの向きにY軸固定オフセット角を加算して前進方向を決定
		// kDirectionOffsetRad を変えることで方向を調整できる
		float offsetRad = PlayerAdvanceInfo::kDirectionOffsetRad;
		float cosA = cosf(offsetRad);
		float sinA = sinf(offsetRad);
		advanceInfo_.direction = {
			forward.x * cosA - forward.z * sinA,  // X成分をY軸回転
			0.0f,
			forward.x * sinA + forward.z * cosA   // Z成分をY軸回転
		};
	}

	/// ===カメラターゲット用の固定位置を登録=== ///
	// 初期化時のプレイヤー位置を固定値として保存し、以降カメラはこの位置を追跡する
	fixedCameraTargetPosition_ = player_->GetTransform().translate;
	fixedCameraTargetRotation_ = player_->GetTransform().rotate;

	/// ===カメラの設定=== ///
	auto followCamera = dynamic_cast<MiiEngine::FollowCamera*>(camera_);
	followCamera->SetStick({ 0.0f, 0.0f });
	// 回転可能型に設定
	followCamera->SetFollowCamera(MiiEngine::FollowCameraType::Orbiting);
	// カメラのターゲットを固定位置に設定（プレイヤーではなく固定値のアドレスを渡す）
	followCamera->SetTarget(&fixedCameraTargetPosition_, &fixedCameraTargetRotation_);
	// 初期オフセットを設定
	followCamera->SetOrbitingOffset(cameraInfo_.startOffset);

	/// ===Playerの設定=== ///
	player_->SetGravity(-9.8f);
	// 初期速度をリセット
	player_->SetVelocity({ 0.0f, 0.0f, 0.0f });

	/// ===初期フェーズを設定=== ///
	currentPhase_ = ClearAnimationPhase::CameraRotation;
}

///-------------------------------------------/// 
/// 更新
///-------------------------------------------///
void GameClearAnimation::Update() {
	/// ===DeltaTimeの取得=== ///
	deltaTime_ = Service::DeltaTime::GetDeltaTime();

	/// ===フェーズごとの更新=== ///
	switch (currentPhase_) {
	case ClearAnimationPhase::CameraRotation:
		UpdateCameraRotation();
		break;
	case ClearAnimationPhase::PlayerAdvance:
		UpdatePlayerAdvance();
		break;
	case ClearAnimationPhase::Completed:
		// 完了後は何もしない
		break;
	}
}

///-------------------------------------------/// 
/// 描画
///-------------------------------------------///
void GameClearAnimation::Draw() {}

///-------------------------------------------/// 
/// 完了フラグの取得
///-------------------------------------------///
bool GameClearAnimation::IsCompleted() const { return currentPhase_ == ClearAnimationPhase::Completed; }

///-------------------------------------------/// 
/// カメラ回転フェーズの更新
///-------------------------------------------///
void GameClearAnimation::UpdateCameraRotation() {
	// タイマーを進める
	cameraInfo_.timer += deltaTime_;

	// 進行度を計算(0.0 ~ 1.0)
	float t = cameraInfo_.timer / cameraInfo_.duration;
	t = (std::min)(t, 1.0f);

	// Easingを適用（滑らかな回転）
	float easedT = Easing::EaseInOutCubic(t);

	// Orbitingカメラの現在のオフセットを滑らかに縮める。
	camera_->SetOrbitingOffset(Math::Lerp(cameraInfo_.startOffset, cameraInfo_.targetOffset, easedT));

	// カメラの回転を補間
	Quaternion currentRotation = Math::SLerp(cameraInfo_.startRotation, cameraInfo_.targetRotation, easedT);
	camera_->SetRotate(currentRotation);

	// 回転完了でプレイヤー前進フェーズへ
	if (cameraInfo_.timer >= cameraInfo_.duration) {
		currentPhase_ = ClearAnimationPhase::PlayerAdvance;
		advanceInfo_.timer = 0.0f;
		// 前進開始時にプレイヤーの重力を無効化
		player_->SetGravity(0.0f);
		player_->SetVelocity({ 0.0f, 0.0f, 0.0f });
	}
}

///-------------------------------------------/// 
/// プレイヤー前進フェーズの更新
///-------------------------------------------///
void GameClearAnimation::UpdatePlayerAdvance() {
	// タイマーを進める
	advanceInfo_.timer += deltaTime_;

	// 進行度を計算(0.0 ~ 1.0)
	float t = advanceInfo_.timer / advanceInfo_.duration;

	if (t <= 1.0f) {
		// EaseInOutで滑らかに加減速
		float easedT = Easing::EaseInOutCubic(t);

		// 速度にイージングを適用
		float speedScale = sinf(easedT * Math::Pi());
		Vector3 velocity = {
			advanceInfo_.direction.x * advanceInfo_.speed * speedScale,
			0.0f,
			advanceInfo_.direction.z * advanceInfo_.speed * speedScale
		};
		player_->SetVelocity(velocity);
		player_->GetGroundOcean()->AddRipple(player_->GetTransform().translate, 0.5f, 0.01f);
	} else {
		// 前進完了：速度を止めてアニメーション終了
		player_->SetVelocity({ 0.0f, 0.0f, 0.0f });
		currentPhase_ = ClearAnimationPhase::Completed;
	}
}
