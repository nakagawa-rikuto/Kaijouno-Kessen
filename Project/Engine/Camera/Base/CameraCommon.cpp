#include "CameraCommon.h"
// Math
#include "Math/sMath.h"
#include "Math/EasingMath.h"
#include "Math/MatrixMath.h"
// Service
#include "Service/GraphicsResourceGetter.h"
#include "Service/DeltaTime.h"
// C++
#include <random>
#include <ctime>
// ImGui
#ifdef USE_IMGUI
#include "imgui.h"
#endif // USE_IMGUI
// Debug
#ifdef _DEBUG
#include "Service/Input.h"
#include <algorithm>
#include <cmath>
#endif // _DEBUG

namespace MiiEngine {
	///-------------------------------------------/// 
	/// Getter
	///-------------------------------------------///
	// WorldMatrix
	const Matrix4x4& CameraCommon::GetWorldMatrix() const { return worldMatrix_; }
	// ViewMatrix
	const Matrix4x4& CameraCommon::GetViewMatrix() const { return viewMatrix_; }
	// ProjectionMatrix
	const Matrix4x4& CameraCommon::GetProjectionMatrix() const { return projectionMatrix_; }
	// ViewProjectionMatrix
	const Matrix4x4& CameraCommon::GetViewProjectionMatrix() const { return viewProjectionMatrix_; }
	// Translate
	const Vector3& CameraCommon::GetTranslate() const { return transform_.translate; }
	// Rotate
	const Quaternion& CameraCommon::GetRotate() const { return transform_.rotate; }

	///-------------------------------------------/// 
	/// Setter
	///-------------------------------------------///
	// Translate
	void CameraCommon::SetTranslate(const Vector3& translate) { transform_.translate = translate; }
	// Rotate
	void CameraCommon::SetRotate(const Quaternion& rotate) { transform_.rotate = rotate; }
	// ForY
	void CameraCommon::SetForY(const float& forY) { horizontalView_ = forY; }
	// AspectRatio
	void CameraCommon::SetAspectRatio(const float& aspect) { aspect_ = aspect; }
	// NearClip
	void CameraCommon::SetNearClip(const float& nearClip) { nearClip_ = nearClip; }
	// FarClip
	void CameraCommon::SetFarClip(const float& farClip) { farClip_ = farClip; }

	///-------------------------------------------/// 
	/// 初期化
	///-------------------------------------------///
	void CameraCommon::Initialize() {
		transform_ = { {1.0f, 1.0f, 1.0f},{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f} };
		horizontalView_ = 0.45f;
		aspect_ = static_cast<float>(Service::GraphicsResourceGetter::GetWindowWidth()) / static_cast<float>(Service::GraphicsResourceGetter::GetWindowHeight());
		nearClip_ = 0.1f;
		farClip_ = 2000.0f;

		UpdateMatrices();
	}

	///-------------------------------------------/// 
	/// 更新
	///-------------------------------------------///
	void CameraCommon::Update() {
		UpdateMatrices();
	}


	///-------------------------------------------/// 
	/// 情報
	///-------------------------------------------///
	void CameraCommon::ImGuiUpdate() {
#ifdef USE_IMGUI
		ImGui::Begin("カメラ");
		ImGui::DragFloat3("位置", &transform_.translate.x, 0.1f);
		ImGui::DragFloat4("回転", &transform_.rotate.x, 0.05f);
		ImGui::DragFloat("Horizontal View", &horizontalView_, 0.01f);
		ImGui::DragFloat("Aspect Ratio", &aspect_, 0.01f);
		ImGui::DragFloat("Near Clip", &nearClip_, 0.01f);
		ImGui::DragFloat("Far Clip", &farClip_, 0.01f);
		ImGui::End();
#endif // USE_IMGUI
	}

	///-------------------------------------------/// 
	/// デバッグ用の更新
	///-------------------------------------------///
	void CameraCommon::DebugUpdate() {
#ifdef _DEBUG
		if (!Service::Input::PushMouse(MouseButtonType::Right)) {
			return;
		}

		constexpr float mouseSensitivity = 0.04f; // マウス感度の調整値
		const float yaw = static_cast<float>(Service::Input::GetMouseDeltaX()) * mouseSensitivity;
		float pitch = static_cast<float>(Service::Input::GetMouseDeltaY()) * mouseSensitivity;
		Quaternion rotation = Normalize(transform_.rotate);

		// 真上や真下を越えてカメラが反転しないようにする。
		if (pitch != 0.0f) {
			const Vector3 forward = Math::RotateVector({ 0.0f, 0.0f, 1.0f }, rotation);
			const float currentPitch = std::atan2(-forward.y, std::hypot(forward.x, forward.z));
			constexpr float maxPitch = 1.55f;
			pitch = std::clamp(currentPitch + pitch, -maxPitch, maxPitch) - currentPitch;
		}
		if (yaw != 0.0f || pitch != 0.0f) {
			// ヨーはワールドY軸、ピッチはカメラのローカルX軸を中心に回す。
			rotation = Normalize(Math::RotateY(yaw) * rotation * Math::RotateX(pitch));
			transform_.rotate = rotation;
		}

		// 回転後のカメラを基準に、WASDで前後左右へ移動する。
		const Vector2 move = Service::Input::GetKeybordWASDValue();
		transform_.translate += Math::RotateVector({ move.x, 0.0f, move.y }, rotation);

		if (Service::Input::PushKey(DIK_SPACE)) {
			transform_.translate.y += 1.0f;
		} else if (Service::Input::PushKey(DIK_LSHIFT)) {
			transform_.translate.y -= 1.0f;
		}
#endif // _DEBUG
	}

	///-------------------------------------------/// 
	/// シェイク開始処理
	///-------------------------------------------///
	void CameraCommon::StartShake(float intensity, float duration, float frequency) {
		isShaking_ = true;
		shakeIntensity_ = intensity;
		shakeDuration_ = duration;
		shakeTimer_ = 0.0f;
		shakeFrequency_ = frequency;

		// ランダムな時間オフセットを生成（各軸で異なる波形にするため）
		static std::random_device rd;
		static std::mt19937 gen(rd());
		std::uniform_real_distribution<float> dist(0.0f, 2.0f * 3.14159f);
		shakeTimeOffset_ = dist(gen);
	}

	///-------------------------------------------/// 
	/// シェイク処理終了
	///-------------------------------------------///
	void CameraCommon::StopShake() {
		isShaking_ = false;
		shakeTimer_ = 0.0f;
		shakeOffset_ = { 0.0f, 0.0f, 0.0f };
	}

	///-------------------------------------------/// 
	/// 行列の更新処理
	///-------------------------------------------///
	void CameraCommon::UpdateMatrices() {
		/// ===シェイク=== ///
		// シェイクの更新
		UpdateShake();
		// シェイクオフセット
		Vector3 finalPosition = transform_.translate + shakeOffset_;

		// 行列の計算
		worldMatrix_ = Math::MakeAffineQuaternionMatrix(transform_.scale, transform_.rotate, finalPosition);
		viewMatrix_ = Math::Inverse4x4(worldMatrix_);

		// プロジェクション行列の更新
		projectionMatrix_ = Math::MakePerspectiveFovMatrix(horizontalView_, aspect_, nearClip_, farClip_);

		// 合成行列
		viewProjectionMatrix_ = Multiply(viewMatrix_, projectionMatrix_);
	}

	///-------------------------------------------/// 
	/// シェイク処理
	///-------------------------------------------///
	void CameraCommon::UpdateShake() {
		if (!isShaking_) {
			shakeOffset_ = { 0.0f, 0.0f, 0.0f };
			return;
		}

		shakeTimer_ += Service::DeltaTime::GetDeltaTime();

		// シェイク終了判定
		if (shakeTimer_ >= shakeDuration_) {
			StopShake();
			return;
		}

		// 減衰カーブ（時間経過とともに弱くなる）
		float decayFactor = 1.0f - (shakeTimer_ / shakeDuration_);
		decayFactor = decayFactor * decayFactor; // 二乗で急激な減衰

		// Sin波を使ったシェイク計算（各軸で異なる位相）
		float time = shakeTimer_ * shakeFrequency_;

		shakeOffset_.x = sin(time + shakeTimeOffset_) * shakeIntensity_ * decayFactor;
		shakeOffset_.y = sin(time + shakeTimeOffset_ + 1.57f) * shakeIntensity_ * decayFactor * 0.7f; // Y軸は少し弱く
		shakeOffset_.z = sin(time + shakeTimeOffset_ + 3.14f) * shakeIntensity_ * decayFactor * 0.5f; // Z軸はさらに弱く

		// ランダム要素を追加してより自然に
		static std::random_device rd;
		static std::mt19937 gen(rd());
		std::uniform_real_distribution<float> randomDist(-0.3f, 0.3f);

		shakeOffset_.x += randomDist(gen) * shakeIntensity_ * decayFactor;
		shakeOffset_.y += randomDist(gen) * shakeIntensity_ * decayFactor * 0.7f;
		shakeOffset_.z += randomDist(gen) * shakeIntensity_ * decayFactor * 0.5f;
	}
}
