#include "FollowCamera.h"
// Math
#include "Math/sMath.h"
#include "Math/EasingMath.h"
#include "Math/MatrixMath.h"
#include "Service/DeltaTime.h"
// ImGUi
#ifdef USE_IMGUI
#include <imgui.h>
#include "Service/Input.h"
#endif // USE_IMGUI
#include <algorithm>
#include <cmath>
#include <numbers>

namespace MiiEngine {
	constexpr float kMinCameraHeight = 0.5f;

	///-------------------------------------------/// 
	/// デストラクタ
	///-------------------------------------------///
	FollowCamera::~FollowCamera() {
		targetPos_ = nullptr;
		targetRot_ = nullptr;
	}

	///-------------------------------------------/// 
	/// FollowCameraの設定
	///-------------------------------------------///
	void FollowCamera::SetFollowCamera(FollowCameraType type) {
		followType_ = type;
	}

	///-------------------------------------------/// 
	/// Getter
	///-------------------------------------------///
	// 追従のオフセットを取得
	const Vector3& FollowCamera::GetOffset() const { return offset_; }
	// 回転型追従カメラのオフセットを取得
	const Vector3& FollowCamera::GetOrbitingOffset() const { return OrbitingOffset_; }

	///-------------------------------------------/// 
	/// Setter
	///-------------------------------------------///
	// 追従対象の座標を設定
	void FollowCamera::SetTarget(Vector3* position, Quaternion* rotation) {
		targetPos_ = position;
		targetRot_ = rotation;
	}

	void FollowCamera::SetLockOnTarget(const std::optional<Vector3>& position) {
		if (position && !lockOnTarget_) {
			lockOnYaw_ = Math::GetYAngle(transform_.rotate);
		}
		lockOnTarget_ = position;
	}
	// 追従のオフセット
	void FollowCamera::SetOffset(const Vector3& offset) { offset_ = offset; }
	void FollowCamera::SetOrbitingOffset(const Vector3& offset) { OrbitingOffset_ = offset; }
	// 追従速度を設定
	void FollowCamera::SetFollowSpeed(float speed) { followSpeed_ = speed; }
	// 回転補間速度
	void FollowCamera::SetLerpSpeed(float speed) { rotationLerpSpeed_ = speed; }
	// 回転の重み
	void FollowCamera::SetStick(const Vector2& stickValue) { stickValue_ = stickValue; }
	// 追従処理の有効設定
	void FollowCamera::SetFollowEnabled(bool enabled) { isFollowEnabled_ = enabled; }

	///-------------------------------------------/// 
	/// 初期化
	///-------------------------------------------///
	void FollowCamera::Initialize() {
		// 基底クラスの初期化を呼ぶ
		CameraCommon::Initialize();
		// タイプ設定
		cameraType_ = CameraType::Follow;
	}

	///-------------------------------------------/// 
	/// 更新
	///-------------------------------------------///
	void FollowCamera::Update() {
		if (isFollowEnabled_ && targetPos_ && targetRot_) {
			// 追従処理
			UpdateFollowCamera();
		}

		// 基底クラスの更新を呼ぶ
		CameraCommon::Update();
	}

	///-------------------------------------------/// 
	/// ImGui情報の更新
	///-------------------------------------------///
	void FollowCamera::ImGuiUpdate() {
#ifdef USE_IMGUI
		ImGui::Begin("FollowCamera");
		ImGui::DragFloat3("Offset", &offset_.x, 0.01f);
		ImGui::DragFloat3("OrbitingOffset_", &OrbitingOffset_.x, 0.01f);
		ImGui::DragFloat("followSpeed_", &followSpeed_, 0.01f);
		ImGui::DragFloat("rotationLerpSpeed_", &rotationLerpSpeed_, 0.01f);
		ImGui::End();
		CameraCommon::ImGuiUpdate();
#endif // USE_IMGUI
	}

	///-------------------------------------------/// 
	/// デバッグ用の更新
	///-------------------------------------------///
	void FollowCamera::DebugUpdate() {
#ifdef USE_IMGUI

		// 回転可能型カメラのデバッグ操作
		if (isFollowEnabled_ && targetPos_ && followType_ == FollowCameraType::Orbiting && !lockOnTarget_) {

			// マウスの移動量を取得
			Vector2 mouseDelta = {
				static_cast<float>(Service::Input::GetMouseDeltaX()),
				static_cast<float>(Service::Input::GetMouseDeltaY())
			};

			// 右クリック状態でマウスを操作することでカメラを回転させる。（例ブレンダー）
			if (Service::Input::PushMouse(MouseButtonType::Right)) {
				// マウス感度の設定
				const float mouseSensitivity = 0.003f;

				// マウスの移動量を回転角度に変換
				float deltaYaw = mouseDelta.x * mouseSensitivity;    // 左右回転（Yaw）
				float deltaPitch = -mouseDelta.y * mouseSensitivity; // 上下回転（Pitch）

				// ターゲット位置からカメラ位置へのベクトルを取得
				Vector3 toCamera = transform_.translate - *targetPos_;

				// Yaw回転（ワールドのY軸周り）
				Quaternion yawRotation = Math::MakeRotateAxisAngle(Vector3(0, 1, 0), deltaYaw);

				// Pitch回転（カメラの右方向軸周り）
				Vector3 rightAxis = Math::RotateVector(Vector3(1, 0, 0), transform_.rotate);
				Quaternion pitchRotation = Math::MakeRotateAxisAngle(rightAxis, deltaPitch);

				// 回転を適用
				Quaternion totalRotation = yawRotation * pitchRotation;
				transform_.rotate = Normalize(totalRotation * transform_.rotate);

				// ターゲットを中心にカメラ位置を回転
				Vector3 newOffset = Math::RotateVector(toCamera, totalRotation);
				transform_.translate = *targetPos_ + newOffset;
			}

			// 中クリック（ホイールクリック）でパン移動
			if (Service::Input::PushMouse(MouseButtonType::Scroll)) {

				// マウス感度の設定
				const float mouseSensitivity = 0.005f;

				// カメラの右方向と上方向のベクトルを取得
				Vector3 rightAxis = Math::RotateVector(Vector3(1, 0, 0), transform_.rotate);
				Vector3 upAxis = Math::RotateVector(Vector3(0, 1, 0), transform_.rotate);

				// マウスの移動量に応じて移動オフセットを計算
				Vector3 moveOffset =
					rightAxis * (-mouseDelta.x * mouseSensitivity) +
					upAxis * (mouseDelta.y * mouseSensitivity);

				// カメラとターゲットを同時に移動（相対位置を維持）
				transform_.translate += moveOffset;
				if (targetPos_) {
					*targetPos_ += moveOffset;
				}
			}

			// マウスホイールでズーム
			float wheelDelta = static_cast<float>(Service::Input::GetMouseDeltaScroll());
			if (debugWheelZoomEnabled_ && wheelDelta != 0.0f) {

				// ズーム感度の設定
				const float zoomSensitivity = 0.05f;

				OrbitingOffset_.z += wheelDelta * zoomSensitivity;
			}
		}
#endif // USE_IMGUI
	}

	///-------------------------------------------/// 
	/// 追従処理
	///-------------------------------------------///
	void FollowCamera::UpdateFollowCamera() {
		switch (followType_) {
		case FollowCameraType::FixedOffset:
			FollowFixedOffset();
			break;
		case FollowCameraType::Interpolated:
			FollowInterpolated();
			break;
		case FollowCameraType::Orbiting:
			FollowOrbiting();
			break;
		case FollowCameraType::CollisionAvoidance:
			FollowCollisionAvoidance();
			break;
		case FollowCameraType::TopDown:
			FollowTopDown();
			break;
		}
	}

	// 回転軸がY座標だけの追従処理
	void FollowCamera::FollowFixedOffset() {
		// 目標の回転（Quaternion）の Yaw 成分のみを取得
		float targetYaw = Math::GetYAngle(*targetRot_);
		Quaternion targetYawRotation = Math::MakeRotateAxisAngle(Vector3(0, 1, 0), targetYaw);

		// オフセットをターゲットの Y 軸回転に基づいて回転
		Vector3 rotatedOffset = Math::RotateVector(offset_, targetYawRotation);

		// 目標位置を算出
		Vector3 targetCameraPos = *targetPos_ + rotatedOffset;

		// カメラの位置を補間（Lerp）で滑らかに移動
		transform_.translate = Math::Lerp(transform_.translate, targetCameraPos, followSpeed_);

		// カメラの回転を Yaw のみに制限して補間
		transform_.rotate = Math::SLerp(transform_.rotate, targetYawRotation, rotationLerpSpeed_);
	}

	// 回転軸がXとY座標の追従処理
	void FollowCamera::FollowInterpolated() {
		// 目標の回転（Quaternion）を取得
		Quaternion targetRotation = *targetRot_;

		// オフセットをターゲットの回転に基づいて回転
		Vector3 rotatedOffset = Math::RotateVector(offset_, targetRotation);

		// 目標位置を算出
		Vector3 targetCameraPos = *targetPos_ + rotatedOffset;

		// カメラの位置を補間（Lerp）で滑らかに移動
		transform_.translate = Math::Lerp(transform_.translate, targetCameraPos, followSpeed_);

		// カメラの回転をスムーズに補間（SLerp を使用）
		//transform_.rotate = Math::SLerp(transform_.rotate, targetRotation, rotationLerpSpeed_);
	}

	// 自分の周りをまわるカメラの追従処理
	void FollowCamera::FollowOrbiting() {
		if (lockOnTarget_) {
			FollowLockOn();
			return;
		}

		// クォータニオンで回転を管理
		Quaternion rotationDelta = Math::IdentityQuaternion();

		// 右スティックのX・Y軸の値を取得 (-32768 ～ 32767)
		float rightStickX = stickValue_.x; // Yaw（左右回転）
		float rightStickY = stickValue_.y; // Pitch（上下回転）

		// デッドゾーン処理（スティックがわずかに傾いたときの無効化）
		const float DEADZONE = 0.2f;
		if (fabs(rightStickX) < DEADZONE) rightStickX = 0.0f;
		if (fabs(rightStickY) < DEADZONE) rightStickY = 0.0f;

		// スティックの入力を回転量に変換
		float deltaYaw = rightStickX * 0.05f;  // 感度調整
		float deltaPitch = rightStickY * 0.05f;

		// カメラが真上／真下を越えて反転しないよう、水平からのPitchを制限する。
		Vector3 currentOffset = Math::RotateVector(OrbitingOffset_, transform_.rotate);
		const float currentPitch = std::atan2(
			currentOffset.y,
			std::sqrt(currentOffset.x * currentOffset.x + currentOffset.z * currentOffset.z));
		constexpr float maxPitch = 1.35f; // 約77度
		constexpr float minPitch = -1.35f;
		const float limitedPitch = std::clamp(currentPitch + deltaPitch, minPitch, maxPitch);
		deltaPitch = limitedPitch - currentPitch;

		// クォータニオンを用いた回転計算
		Quaternion yawRotation = Math::MakeRotateAxisAngle(
			Vector3(0, 1, 0), deltaYaw);
		Quaternion pitchRotation = Math::MakeRotateAxisAngle(
			Math::RotateVector(Vector3(1, 0, 0), yawRotation * transform_.rotate), deltaPitch);

		// 回転の補間
		rotationDelta = pitchRotation * yawRotation;

		// 累積回転を更新
		transform_.rotate = rotationDelta * transform_.rotate;


		offset_ = OrbitingOffset_;

		// 回転を適用
		offset_ = Math::RotateVector(offset_, transform_.rotate);

		// 地面（Y=0）より下にカメラが入る場合、オフセット全体を縮めて地上に留める。
		if (offset_.y < 0.0f && targetPos_->y + offset_.y < kMinCameraHeight) {
			const float allowedDrop = (std::max)(targetPos_->y - kMinCameraHeight, 0.0f);
			const float scale = allowedDrop / -offset_.y;
			offset_ = offset_ * std::clamp(scale, 0.0f, 1.0f);
		}

		transform_.translate = offset_ + *targetPos_;
		if (transform_.translate.y < kMinCameraHeight) {
			transform_.translate.y = kMinCameraHeight;
		}

		transform_.rotate = Normalize(transform_.rotate); // クォータニオンを正規化して数値誤差を防ぐ
	}

	void FollowCamera::FollowLockOn() {
		const float blend = std::clamp(12.0f * Service::DeltaTime::GetDeltaTime(), 0.0f, 1.0f);
		if (blend == 0.0f) {
			return;
		}

		// プレイヤーの背後からボスを見る。真上にいるときは直前の方位を使う。
		const Vector3 toEnemy = *lockOnTarget_ - *targetPos_;
		const float enemyHorizontalDistance = std::hypot(toEnemy.x, toEnemy.z);
		if (enemyHorizontalDistance > 1.0f) {
			const float desiredYaw = std::atan2(toEnemy.x, toEnemy.z);
			constexpr float fullTurn = 2.0f * std::numbers::pi_v<float>;
			lockOnYaw_ += std::remainder(desiredYaw - lockOnYaw_, fullTurn) * blend;
		}

		// ボスが近くで跳び上がったときは、上下に離れた両者が入るようにカメラを引く。
		Vector3 orbitOffset = OrbitingOffset_;
		const float framingDistance = std::abs(toEnemy.y) * 3.0f - enemyHorizontalDistance;
		orbitOffset.z = (std::min)(orbitOffset.z, -framingDistance);
		transform_.translate = *targetPos_ + Math::RotateVector(orbitOffset, Math::RotateY(lockOnYaw_));
		transform_.translate.y = (std::max)(transform_.translate.y, kMinCameraHeight);
		offset_ = transform_.translate - *targetPos_;

		// カメラから見た両者の方向を合わせ、高低差があっても両者を画面に収める。
		const Vector3 playerDirection = Normalize(*targetPos_ - transform_.translate);
		const Vector3 enemyDirection = Normalize(*lockOnTarget_ - transform_.translate);
		const Vector3 lookDirection = playerDirection + enemyDirection;
		const float horizontalLength = std::hypot(lookDirection.x, lookDirection.z);
		if (horizontalLength > 0.001f) {
			const float yaw = std::atan2(lookDirection.x, lookDirection.z);
			const float pitch = -std::atan2(lookDirection.y, horizontalLength);
			const Quaternion desiredRotation = Math::RotateY(yaw) * Math::RotateX(pitch);
			transform_.rotate = Normalize(Math::SLerp(transform_.rotate, desiredRotation, blend));
		}
	}

	// 障害物を避ける追従処理
	void FollowCamera::FollowCollisionAvoidance() {
		// プレイヤーの回転を基にY軸回転行列を作成
		Matrix4x4 rotationMatrix = Math::MakeRotateYMatrix(targetRot_->y);

		// オフセットを回転行列で変換し、適切な位置に調整
		Vector3 rotatedOffset = Math::TransformVector(offset_, rotationMatrix);

		// 目標位置を算出
		Vector3 targetCameraPos = *targetPos_ + rotatedOffset;

		// 障害物の有無をチェック（レイキャストを使用予定）
		bool hitWall = false; // ここにレイキャストを実装する（仮）

		// 壁がある場合はターゲットに寄る
		if (hitWall) {
			transform_.translate = Math::Lerp(transform_.translate, *targetPos_, followSpeed_);
		} else {
			transform_.translate = Math::Lerp(transform_.translate, targetCameraPos, followSpeed_);
		}

		// カメラの向きをプレイヤーの回転に合わせる
		transform_.rotate = *targetRot_;
	}

	///-------------------------------------------/// 
	/// 上からの見下ろしカメラの追従処理
	///-------------------------------------------///
	void FollowCamera::FollowTopDown() {
		const float deadzone = 0.1f;
		const float radius = 15.0f; // 回転半径（お好みで）

		Vector3 desiredPosition = *targetPos_ + offset_; // デフォルト位置（追従対象の真上）

		// スティック入力がある場合はカメラを円運動させる
		if (fabsf(stickValue_.x) > deadzone || fabsf(stickValue_.y) > deadzone) {
			// 入力ベクトルの正規化（方向ベクトル）
			Vector2 norm = Normalize(stickValue_);

			// 円上の位置を計算
			Vector3 offsetCircle = {
				norm.x * radius,
				offset_.y,           // Y（高さ）は固定
				norm.y * radius
			};

			Vector3 translate = offset_ + *targetPos_;
			translate.y = 1.0f;

			desiredPosition = translate + offsetCircle;
		}

		// カメラの位置を補間で滑らかに移動
		transform_.translate = Math::Lerp(transform_.translate, desiredPosition, followSpeed_);
	}
}
