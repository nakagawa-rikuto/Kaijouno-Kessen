///===Include===///
// 対応するヘッダー
#include "GameClearAnimation.h"
// ゲーム
#include "application/Game/Entity/Player/Player.h"
// エンジン
#include "Engine/Camera/FollowCamera.h"
// 数学
#include "Math/EasingMath.h"
#include "Math/sMath.h"
// サービス
#include "Service/DeltaTime.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>
#include <numbers>

///-------------------------------------------///
/// カメラの周回と正面での待機時間が終わったかを返す
///-------------------------------------------///
bool GameClearAnimation::IsCompleted() const {
	return elapsed_ >= orbitDuration_ + kFrontHoldSeconds_;
}

///-------------------------------------------///
/// クリア演出用のカメラを設定し、現在の視点からプレイヤーの正面へ戻る周回経路を求める
///-------------------------------------------///
void GameClearAnimation::Initialize(const Player& player, MiiEngine::FollowCamera& camera) {
	// 通常の追従とシェイクを止め、演出でカメラを操作する。
	camera_ = &camera;
	camera_->SetFollowEnabled(false);
	camera_->StopShake();

	// プレイヤーの位置と向きから、注視点と正面の角度を決める。
	const auto playerTransform = player.GetTransform();
	focus_ = playerTransform.translate + Vector3{ 0.0f, kFocusHeight_, 0.0f };
	frontAngle_ = Math::GetYAngle(playerTransform.rotate);
	startRotation_ = camera_->GetRotate();

	// 現在のカメラ位置を、注視点からの距離・高さ・角度に分ける。
	const Vector3 offset = camera_->GetTranslate() - focus_;
	startRadius_ = std::hypot(offset.x, offset.z);
	startHeight_ = offset.y;
	startAngle_ = startRadius_ > 0.001f ? std::atan2(offset.x, offset.z) : frontAngle_;

	// 現在の視点から正面までの最短角に一周分を加え、動きを途中で止めずに正面へ戻る。
	constexpr float kFullTurn = 2.0f * std::numbers::pi_v<float>;
	const float angleToFront = std::remainder(frontAngle_ - startAngle_, kFullTurn);
	sweepAngle_ = angleToFront + std::copysign(kFullTurn, angleToFront);
	orbitDuration_ = kSecondsPerTurn_ * std::abs(sweepAngle_) / kFullTurn;
	elapsed_ = 0.0f;
}

///-------------------------------------------///
/// 周回の進行に合わせてカメラの位置を求め、プレイヤーへ向くよう回転を補間する
///-------------------------------------------///
void GameClearAnimation::Update() {
	// 周回の進行率を求め、カメラをプレイヤーの正面に向けて移動させる。
	elapsed_ += Service::DeltaTime::GetDeltaTime();
	const float progress = std::clamp(elapsed_ / orbitDuration_, 0.0f, 1.0f);
	const float eased = Easing::EaseInOutSine(progress);
	const float angle = progress < 1.0f ? startAngle_ + sweepAngle_ * eased : frontAngle_;
	const float radius = std::lerp(startRadius_, kCameraRadius_, eased);
	const float height = std::lerp(startHeight_, kCameraHeight_, eased);
	Vector3 position = focus_ + Vector3{ std::sin(angle) * radius, height, std::cos(angle) * radius };
	position.y = (std::max)(position.y, kMinCameraHeight_);

	// 現在位置から注視点を見る回転を求める。
	const Vector3 lookDirection = focus_ - position;
	const float horizontalDistance = std::hypot(lookDirection.x, lookDirection.z);
	const float yaw = angle + std::numbers::pi_v<float>;
	const float pitch = -std::atan2(lookDirection.y, horizontalDistance);
	const Quaternion lookRotation = Math::RotateY(yaw) * Math::RotateX(pitch);

	// 演出直前の回転から注視方向へ補間し、カメラに姿勢を反映する。
	const float lookBlend = Easing::EaseInOutSine(std::clamp(elapsed_ / kLookBlendSeconds_, 0.0f, 1.0f));
	camera_->SetTranslate(position);
	camera_->SetRotate(Math::SLerp(startRotation_, lookRotation, lookBlend));
}
