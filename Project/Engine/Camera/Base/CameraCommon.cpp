///===Include===///
// 対応するヘッダー
#include "CameraCommon.h"
// Math
#include "Math/sMath.h"
#include "Math/EasingMath.h"
#include "Math/MatrixMath.h"
// Service
#include "Service/GraphicsResourceGetter.h"
#include "Service/DeltaTime.h"
// ImGui
#ifdef USE_IMGUI
// 関連ヘッダー
#include "imgui.h"
#endif // USE_IMGUI
// Debug
#ifdef _DEBUG
// サービス
#include "Service/Input.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>
#endif // _DEBUG

namespace MiiEngine {
	///-------------------------------------------///
	/// カメラの基準位置を設定する
	///-------------------------------------------///
	void CameraCommon::SetTranslate(const Vector3& translate) { transform_.translate = translate; }

	///-------------------------------------------///
	/// カメラの回転を設定する
	///-------------------------------------------///
	void CameraCommon::SetRotate(const Quaternion& rotate) { transform_.rotate = rotate; }

	///-------------------------------------------///
	/// 透視投影に使う垂直視野角をラジアンで設定する
	///-------------------------------------------///
	void CameraCommon::SetForY(const float& forY) { horizontalView_ = forY; }

	///-------------------------------------------///
	/// 透視投影に使う画面の横幅と高さの比を設定する
	///-------------------------------------------///
	void CameraCommon::SetAspectRatio(const float& aspect) { aspect_ = aspect; }

	///-------------------------------------------///
	/// 透視投影の手前側のクリップ距離を設定する
	///-------------------------------------------///
	void CameraCommon::SetNearClip(const float& nearClip) { nearClip_ = nearClip; }

	///-------------------------------------------///
	/// 透視投影の奥側のクリップ距離を設定する
	///-------------------------------------------///
	void CameraCommon::SetFarClip(const float& farClip) { farClip_ = farClip; }

	///-------------------------------------------///
	/// シェイクを反映したカメラのワールド行列を返す
	///-------------------------------------------///
	const Matrix4x4& CameraCommon::GetWorldMatrix() const { return worldMatrix_; }

	///-------------------------------------------///
	/// ワールド座標をカメラ座標へ変換するビュー行列を返す
	///-------------------------------------------///
	const Matrix4x4& CameraCommon::GetViewMatrix() const { return viewMatrix_; }

	///-------------------------------------------///
	/// 現在の透視投影行列を返す
	///-------------------------------------------///
	const Matrix4x4& CameraCommon::GetProjectionMatrix() const { return projectionMatrix_; }

	///-------------------------------------------///
	/// ビュー行列と投影行列の積を返す
	///-------------------------------------------///
	const Matrix4x4& CameraCommon::GetViewProjectionMatrix() const { return viewProjectionMatrix_; }

	///-------------------------------------------///
	/// シェイクを加える前のカメラの基準位置を返す
	///-------------------------------------------///
	const Vector3& CameraCommon::GetTranslate() const { return transform_.translate; }

	///-------------------------------------------///
	/// カメラの回転をクォータニオンで返す
	///-------------------------------------------///
	const Quaternion& CameraCommon::GetRotate() const { return transform_.rotate; }

	///-------------------------------------------///
	/// カメラの姿勢と透視投影の初期値を設定し、行列を作る
	///-------------------------------------------///
	void CameraCommon::Initialize() {
		// 拡大率・回転・位置を初期姿勢に戻す。
		transform_ = { {1.0f, 1.0f, 1.0f},{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f} };

		// ウィンドウのアスペクト比と透視投影の初期値を設定する。
		horizontalView_ = 0.45f;
		aspect_ = static_cast<float>(Service::GraphicsResourceGetter::GetWindowWidth()) /
			static_cast<float>(Service::GraphicsResourceGetter::GetWindowHeight());
		nearClip_ = 0.1f;
		farClip_ = 2000.0f;

		// 現在の設定を描画用の行列に反映する。
		UpdateMatrices();
	}

	///-------------------------------------------///
	/// シェイクを進め、現在の姿勢と投影の設定から行列を更新する
	///-------------------------------------------///
	void CameraCommon::Update() {
		UpdateMatrices();
	}

	///-------------------------------------------///
	/// カメラの位置・回転と投影パラメータを編集する ImGui 欄を表示する
	///-------------------------------------------///
	void CameraCommon::ImGuiUpdate() {
#ifdef USE_IMGUI
		ImGui::Begin("カメラ");

		// カメラの基準位置と回転を編集する。
		ImGui::DragFloat3("位置", &transform_.translate.x, 0.1f);
		ImGui::DragFloat4("回転", &transform_.rotate.x, 0.05f);

		// 視野角、アスペクト比、クリップ距離を編集する。
		ImGui::DragFloat("Horizontal View", &horizontalView_, 0.01f);
		ImGui::DragFloat("Aspect Ratio", &aspect_, 0.01f);
		ImGui::DragFloat("Near Clip", &nearClip_, 0.01f);
		ImGui::DragFloat("Far Clip", &farClip_, 0.01f);
		ImGui::End();
#endif // USE_IMGUI
	}

	///-------------------------------------------///
	/// マウスとキーボードのデバッグ入力を、カメラの回転と移動に反映する
	///-------------------------------------------///
	void CameraCommon::DebugUpdate() {
#ifdef _DEBUG
		if (!Service::Input::PushMouse(MouseButtonType::Right)) {
			return;
		}

		// マウスの移動量からヨーとピッチの変化量を求める。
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
			// ヨーはワールド Y 軸、ピッチはカメラのローカル X 軸を中心に回す。
			rotation = Normalize(Math::RotateY(yaw) * rotation * Math::RotateX(pitch));
			transform_.rotate = rotation;
		}

		// 回転後のカメラを基準に、WASDで前後左右へ移動する。
		const Vector2 move = Service::Input::GetKeybordWASDValue();
		transform_.translate += Math::RotateVector({ move.x, 0.0f, move.y }, rotation);

		// スペースキーと左 Shift キーでワールド Y 軸に沿って昇降する。
		if (Service::Input::PushKey(DIK_SPACE)) {
			transform_.translate.y += 1.0f;
		} else if (Service::Input::PushKey(DIK_LSHIFT)) {
			transform_.translate.y -= 1.0f;
		}
#endif // _DEBUG
	}

	///-------------------------------------------///
	/// シェイクの強さ・時間・周波数を設定し、初期位相を決める
	///-------------------------------------------///
	void CameraCommon::StartShake(float intensity, float duration, float frequency) {
		// 初回のシェイクで、このカメラ専用の乱数生成器を初期化する。
		if (!shakeRandom_) {
			shakeRandom_.emplace(std::random_device{}());
		}

		// シェイクの設定と経過時間をリセットする。
		isShaking_ = true;
		shakeIntensity_ = intensity;
		shakeDuration_ = duration;
		shakeTimer_ = 0.0f;
		shakeFrequency_ = frequency;

		// シェイクの開始位相を毎回抽選する。
		std::uniform_real_distribution<float> dist(0.0f, 2.0f * 3.14159f);
		shakeTimeOffset_ = dist(*shakeRandom_);
	}

	///-------------------------------------------///
	/// シェイクを終了し、経過時間と位置の揺れをリセットする
	///-------------------------------------------///
	void CameraCommon::StopShake() {
		isShaking_ = false;
		shakeTimer_ = 0.0f;
		shakeOffset_ = { 0.0f, 0.0f, 0.0f };
	}

	///-------------------------------------------///
	/// 基準位置に揺れを加え、ワールド・ビュー・投影・合成行列を作る
	///-------------------------------------------///
	void CameraCommon::UpdateMatrices() {
		// シェイクを更新し、基準位置に揺れを加える。
		UpdateShake();
		Vector3 finalPosition = transform_.translate + shakeOffset_;

		// 揺れを加えた姿勢でワールド行列を作り、逆行列をビュー行列にする。
		worldMatrix_ = Math::MakeAffineQuaternionMatrix(transform_.scale, transform_.rotate, finalPosition);
		viewMatrix_ = Math::Inverse4x4(worldMatrix_);

		// 垂直視野角・アスペクト比・クリップ距離から透視投影行列を作る。
		projectionMatrix_ = Math::MakePerspectiveFovMatrix(horizontalView_, aspect_, nearClip_, farClip_);

		// ビュー行列と投影行列を掛けて描画用の合成行列を作る。
		viewProjectionMatrix_ = Multiply(viewMatrix_, projectionMatrix_);
	}

	///-------------------------------------------///
	/// シェイクの経過時間に応じて減衰と揺らぎを加え、位置のずれを更新する
	///-------------------------------------------///
	void CameraCommon::UpdateShake() {
		if (!isShaking_) {
			shakeOffset_ = { 0.0f, 0.0f, 0.0f };
			return;
		}

		// フレームの経過時間を加え、シェイクの終了時刻を判定する。
		shakeTimer_ += Service::DeltaTime::GetDeltaTime();
		if (shakeTimer_ >= shakeDuration_) {
			StopShake();
			return;
		}

		// 残り時間の割合の二乗で、振幅を徐々に弱める。
		float decayFactor = 1.0f - (shakeTimer_ / shakeDuration_);
		decayFactor = decayFactor * decayFactor; // 二乗で急激な減衰

		// 軸ごとの位相差と振幅を使い、正弦波の揺れを求める。
		float time = shakeTimer_ * shakeFrequency_;

		shakeOffset_.x = sin(time + shakeTimeOffset_) * shakeIntensity_ * decayFactor;
		shakeOffset_.y = sin(time + shakeTimeOffset_ + 1.57f) * shakeIntensity_ * decayFactor * 0.7f; // Y軸は少し弱く
		shakeOffset_.z = sin(time + shakeTimeOffset_ + 3.14f) * shakeIntensity_ * decayFactor * 0.5f; // Z軸はさらに弱く

		// 振幅と減衰に応じて各軸にランダムな揺らぎを足す。
		std::uniform_real_distribution<float> randomDist(-0.3f, 0.3f);

		shakeOffset_.x += randomDist(*shakeRandom_) * shakeIntensity_ * decayFactor;
		shakeOffset_.y += randomDist(*shakeRandom_) * shakeIntensity_ * decayFactor * 0.7f;
		shakeOffset_.z += randomDist(*shakeRandom_) * shakeIntensity_ * decayFactor * 0.5f;
	}
}
