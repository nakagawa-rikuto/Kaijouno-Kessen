///===Include===///
// 対応するヘッダー
#include "FollowCamera.h"
// Math
#include "Math/sMath.h"
#include "Math/EasingMath.h"
#include "Math/MatrixMath.h"
// サービス
#include "Service/DeltaTime.h"
// ImGUi
#ifdef USE_IMGUI
// 外部ライブラリ・Windows SDK
#include <imgui.h>
// サービス
#include "Service/Input.h"
#endif // USE_IMGUI
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>
#include <numbers>

namespace MiiEngine {
	///-------------------------------------------///
	/// デバッグ操作中のホイールズームの有効・無効を設定する。
	///-------------------------------------------///
	void FollowCamera::SetDebugWheelZoomEnabled(bool enabled) {
		debugWheelZoomEnabled_ = enabled;
	}

	///-------------------------------------------///
	/// 追従位置を計算する方式を切り替える
	///-------------------------------------------///
	void FollowCamera::SetFollowCamera(FollowCameraType type) {
		followType_ = type;
	}

	///-------------------------------------------///
	/// 追従対象の位置と回転を参照するためのポインターを設定する
	///-------------------------------------------///
	void FollowCamera::SetTarget(Vector3* position, Quaternion* rotation) {
		targetPos_ = position;
		targetRot_ = rotation;
	}

	///-------------------------------------------///
	/// 注視点の設定または解除を行い、新しくロックオンしたときの方位を記録する
	///-------------------------------------------///
	void FollowCamera::SetLockOnTarget(const std::optional<Vector3>& position) {
		// ロックオン開始時のカメラ方位を覚え、注視点が真上にある場合にも使えるようにする。
		if (position && !lockOnTarget_) {
			lockOnYaw_ = Math::GetYAngle(transform_.rotate);
		}
		lockOnTarget_ = position;
	}

	///-------------------------------------------///
	/// 通常の追従に使う基準オフセットを設定する
	///-------------------------------------------///
	void FollowCamera::SetOffset(const Vector3& offset) { offset_ = offset; }

	///-------------------------------------------///
	/// 回転追従で使う基準オフセットを設定する
	///-------------------------------------------///
	void FollowCamera::SetOrbitingOffset(const Vector3& offset) { OrbitingOffset_ = offset; }

	///-------------------------------------------///
	/// 追従位置の補間係数を設定する
	///-------------------------------------------///
	void FollowCamera::SetFollowSpeed(float speed) { followSpeed_ = speed; }

	///-------------------------------------------///
	/// 追従時の回転の補間係数を設定する
	///-------------------------------------------///
	void FollowCamera::SetLerpSpeed(float speed) { rotationLerpSpeed_ = speed; }

	///-------------------------------------------///
	/// 回転追従や見下ろし追従に使うスティック入力を保存する
	///-------------------------------------------///
	void FollowCamera::SetStick(const Vector2& stickValue) { stickValue_ = stickValue; }

	///-------------------------------------------///
	/// 追従対象に合わせてカメラを更新するか設定する
	///-------------------------------------------///
	void FollowCamera::SetFollowEnabled(bool enabled) { isFollowEnabled_ = enabled; }

	///-------------------------------------------///
	/// ロックオンの注視点が設定されているかを返す。
	///-------------------------------------------///
	bool FollowCamera::HasLockOnTarget() const {
		return lockOnTarget_.has_value();
	}

	///-------------------------------------------///
	/// 現在のロックオンの注視点への参照を返す。
	///-------------------------------------------///
	const std::optional<Vector3>& FollowCamera::GetLockOnTarget() const {
		return lockOnTarget_;
	}

	///-------------------------------------------///
	/// 追従処理が保持するオフセットを返す
	///-------------------------------------------///
	const Vector3& FollowCamera::GetOffset() const { return offset_; }

	///-------------------------------------------///
	/// 回転追従で回転を適用する前の基準オフセットを返す
	///-------------------------------------------///
	const Vector3& FollowCamera::GetOrbitingOffset() const { return OrbitingOffset_; }

	///-------------------------------------------///
	/// 追従対象の位置と回転への参照を解除する
	///-------------------------------------------///
	FollowCamera::~FollowCamera() {
		targetPos_ = nullptr;
		targetRot_ = nullptr;
	}

	///-------------------------------------------///
	/// カメラ共通の設定と行列を初期化し、追従カメラの種別を設定する
	///-------------------------------------------///
	void FollowCamera::Initialize() {
		// 基底クラスの初期化を呼ぶ
		CameraCommon::Initialize();

		// タイプ設定
		cameraType_ = CameraType::Follow;
	}

	///-------------------------------------------///
	/// 有効な追従を処理し、シェイクと描画用の行列を更新する
	///-------------------------------------------///
	void FollowCamera::Update() {
		// 追従を有効にしており、対象の位置と回転を参照できる場合に追従処理を行う。
		if (isFollowEnabled_ && targetPos_ && targetRot_) {
			UpdateFollowCamera();
		}

		// 追従後の位置と向きで、シェイクと描画用の行列を更新する。
		CameraCommon::Update();
	}

	///-------------------------------------------///
	/// 追従オフセット・補間係数と共通のカメラ設定を表示する
	///-------------------------------------------///
	void FollowCamera::ImGuiUpdate() {
#ifdef USE_IMGUI
		ImGui::Begin("FollowCamera");

		// 追従位置と回転の調整値を編集する。
		ImGui::DragFloat3("Offset", &offset_.x, 0.01f);
		ImGui::DragFloat3("OrbitingOffset_", &OrbitingOffset_.x, 0.01f);
		ImGui::DragFloat("followSpeed_", &followSpeed_, 0.01f);
		ImGui::DragFloat("rotationLerpSpeed_", &rotationLerpSpeed_, 0.01f);
		ImGui::End();
		CameraCommon::ImGuiUpdate();
#endif // USE_IMGUI
	}

	///-------------------------------------------///
	/// 回転追従中のマウス入力を周回・パン・ズームに反映する
	///-------------------------------------------///
	void FollowCamera::DebugUpdate() {
#ifdef USE_IMGUI

		// 回転可能型カメラのデバッグ操作
		if (isFollowEnabled_ && targetPos_ && followType_ == FollowCameraType::Orbiting && !lockOnTarget_) {
			// 回転とパンに共通で使うマウスの移動量を取得する。
			Vector2 mouseDelta = {
				static_cast<float>(Service::Input::GetMouseDeltaX()),
				static_cast<float>(Service::Input::GetMouseDeltaY())
			};

			// 右ドラッグで対象を中心にカメラの位置と向きを回転させる。
			if (Service::Input::PushMouse(MouseButtonType::Right)) {
				// マウスの移動量を回転角度に変換する。
				const float mouseSensitivity = 0.003f;

				float deltaYaw = mouseDelta.x * mouseSensitivity;    // 左右回転（Yaw）
				float deltaPitch = -mouseDelta.y * mouseSensitivity; // 上下回転（Pitch）

				// 対象から見たカメラの位置と、ヨー・ピッチの回転軸を求める。
				Vector3 toCamera = transform_.translate - *targetPos_;
				Quaternion yawRotation = Math::MakeRotateAxisAngle(Vector3(0, 1, 0), deltaYaw);

				Vector3 rightAxis = Math::RotateVector(Vector3(1, 0, 0), transform_.rotate);
				Quaternion pitchRotation = Math::MakeRotateAxisAngle(rightAxis, deltaPitch);

				// 両軸の回転を合成し、カメラの姿勢と対象から見た位置に適用する。
				Quaternion totalRotation = yawRotation * pitchRotation;
				transform_.rotate = Normalize(totalRotation * transform_.rotate);

				Vector3 newOffset = Math::RotateVector(toCamera, totalRotation);
				transform_.translate = *targetPos_ + newOffset;
			}

			// 中ドラッグでカメラと対象を同じ量だけ移動させる。
			if (Service::Input::PushMouse(MouseButtonType::Scroll)) {
				// パン移動に使うカメラの右方向と上方向を求める。
				const float mouseSensitivity = 0.005f;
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
				// 基準オフセットの奥行きにホイール入力を足す。
				const float zoomSensitivity = 0.05f;

				OrbitingOffset_.z += wheelDelta * zoomSensitivity;
			}
		}
#endif // USE_IMGUI
	}

	///-------------------------------------------///
	/// 選択した追従方式に対応する更新処理を呼び出す
	///-------------------------------------------///
	void FollowCamera::UpdateFollowCamera() {
		// 追従方式に応じてカメラの位置と向きを更新する。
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

	///-------------------------------------------///
	/// 対象のヨーでオフセットを回し、カメラの位置と向きを補間する
	///-------------------------------------------///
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

	///-------------------------------------------///
	/// 対象の回転をオフセットに反映し、目標位置へカメラを補間する
	///-------------------------------------------///
	void FollowCamera::FollowInterpolated() {
		// 目標の回転（Quaternion）を取得
		Quaternion targetRotation = *targetRot_;

		// オフセットをターゲットの回転に基づいて回転
		Vector3 rotatedOffset = Math::RotateVector(offset_, targetRotation);

		// 目標位置を算出
		Vector3 targetCameraPos = *targetPos_ + rotatedOffset;

		// カメラの位置を補間（Lerp）で滑らかに移動
		transform_.translate = Math::Lerp(transform_.translate, targetCameraPos, followSpeed_);
	}

	///-------------------------------------------///
	/// スティック入力またはロックオンに応じて対象の周りのカメラ位置と向きを更新する
	///-------------------------------------------///
	void FollowCamera::FollowOrbiting() {
		// 注視点が設定されている間はロックオン用の追従処理に切り替える。
		if (lockOnTarget_) {
			FollowLockOn();
			return;
		}

		// クォータニオンで回転を管理
		Quaternion rotationDelta = Math::IdentityQuaternion();

		// 右スティックの X と Y をヨーとピッチの入力に使う。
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

		// ヨーとピッチを合成して、カメラの累積回転に適用する。
		rotationDelta = pitchRotation * yawRotation;
		transform_.rotate = rotationDelta * transform_.rotate;

		// 周回の基準オフセットを現在のカメラ姿勢で回転する。
		offset_ = OrbitingOffset_;
		offset_ = Math::RotateVector(offset_, transform_.rotate);

		// 地面（Y=0）より下にカメラが入る場合、オフセット全体を縮めて地上に留める。
		if (offset_.y < 0.0f && targetPos_->y + offset_.y < kMinCameraHeight_) {
			const float allowedDrop = (std::max)(targetPos_->y - kMinCameraHeight_, 0.0f);
			const float scale = allowedDrop / -offset_.y;
			offset_ = offset_ * std::clamp(scale, 0.0f, 1.0f);
		}

		// 対象の位置にオフセットを加え、カメラの最低高度を保証する。
		transform_.translate = offset_ + *targetPos_;
		if (transform_.translate.y < kMinCameraHeight_) {
			transform_.translate.y = kMinCameraHeight_;
		}

		transform_.rotate = Normalize(transform_.rotate); // クォータニオンを正規化して数値誤差を防ぐ
	}

	///-------------------------------------------///
	/// 追従対象とロックオンの注視点が画面に収まるよう位置と向きを調整する
	///-------------------------------------------///
	void FollowCamera::FollowLockOn() {
		// フレームの経過時間から方位と回転に使う補間係数を求める。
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
		transform_.translate.y = (std::max)(transform_.translate.y, kMinCameraHeight_);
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

	///-------------------------------------------///
	/// 対象の回転を使って追従位置と向きを決める
	///-------------------------------------------///
	void FollowCamera::FollowCollisionAvoidance() {
		// 対象の回転からオフセットを変換し、追従の目標位置を求める。
		Matrix4x4 rotationMatrix = Math::MakeRotateYMatrix(targetRot_->y);

		Vector3 rotatedOffset = Math::TransformVector(offset_, rotationMatrix);

		// 目標位置を算出
		Vector3 targetCameraPos = *targetPos_ + rotatedOffset;

		// レイキャストを実装するまでは、障害物なしとして扱う。
		bool hitWall = false;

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
	/// スティック方向に応じた見下ろし位置を求め、現在位置から補間する
	///-------------------------------------------///
	void FollowCamera::FollowTopDown() {
		const float deadzone = 0.1f;
		const float radius = 15.0f; // 回転半径（お好みで）

		// 追従対象の位置と基準オフセットから、入力がない場合の目標位置を求める。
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
