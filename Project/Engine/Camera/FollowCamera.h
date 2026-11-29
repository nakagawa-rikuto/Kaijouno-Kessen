#pragma once
/// ===Include=== ///
#include "Base/CameraCommon.h"
#include <optional>

namespace MiiEngine {

	/// === カメラの種類を表す列挙型 === ///
	enum class FollowCameraType {
		FixedOffset,        // 固定オフセット型（一定のオフセット距離で追従）
		Interpolated,       // スムージング追従型（補間で滑らかに追従）
		Orbiting,           // 回転可能型（対象の周りを回るカメラ）
		CollisionAvoidance, // 衝突回避型（障害物を避ける）
		TopDown,           // 上からの視点
	};

	///=====================================================/// 
	/// 追従カメラクラス
	///=====================================================///
	class FollowCamera : public CameraCommon {
	public:
		FollowCamera() = default;
		~FollowCamera() override;

		/// <summary>
		/// 初期化
		/// </summary>
		void Initialize() override;

		/// <summary>
		/// 更新
		/// </summary>
		void Update() override;

		/// <summary>
		/// ImGui情報の更新
		/// </summary>
		void ImGuiUpdate() override;

		/// <summary>
		/// デバッグ用の更新処理を実行します。
		/// </summary>
		void DebugUpdate() override;

		/// <summary>
		/// 追従カメラの種類を設定
		/// </summary>
		/// <param name="type">設定するフォローカメラの種類（FollowCameraType 型）。</param>
		void SetFollowCamera(FollowCameraType type);

	public: /// ===Getter=== ///

		const Vector3& GetOffset() const;
		const Vector3& GetOrbitingOffset() const;
		bool HasLockOnTarget() const { return lockOnTarget_.has_value(); }
		const std::optional<Vector3>& GetLockOnTarget() const { return lockOnTarget_; }

	public:/// ===Setter=== ///
		// 追従対象の座標を設定
		void SetTarget(Vector3* position, Quaternion* rotation);
		// 回転型カメラの注視対象を設定・解除する
		void SetLockOnTarget(const std::optional<Vector3>& position);
		// 追従オフセット
		void SetOffset(const Vector3& offset);
		// 回転型追従カメラのオフセット
		void SetOrbitingOffset(const Vector3& offset);
		// 追従速度を設定
		void SetFollowSpeed(float speed);
		// 回転補間速度を設定
		void SetLerpSpeed(float speed);
		// スティック入力
		void SetStick(const Vector2& stickValue);
		// 追従処理の有効設定
		void SetFollowEnabled(bool enabled);
		void SetDebugWheelZoomEnabled(bool enabled) { debugWheelZoomEnabled_ = enabled; }

	private:/// ===変数=== ///
		/// ===追従=== ///
		Vector3* targetPos_ = nullptr;  // 追従対象の座標ポインタ
		Quaternion* targetRot_ = nullptr;  // 追従対象の回転ポインタ
		Vector3 offset_ = { 0.0f, 0.0f, -20.0f }; // カメラの初期オフセット
		Vector3 OrbitingOffset_ = { 0.0f, 0.5f, -20.0f }; // 回転カメラ用オフセット
		float followSpeed_ = 0.1f;      // 追従速度
		float rotationLerpSpeed_ = 0.1f; // 回転補間速度

		Vector2 stickValue_ = { 0.0f, 0.0f }; // スティック入力値
		std::optional<Vector3> lockOnTarget_;
		float lockOnYaw_ = 0.0f;

		FollowCameraType followType_ = FollowCameraType::FixedOffset; // デフォルトカメラタイプ

		bool isFollowEnabled_ = true; // 追従処理の有効設定
		bool debugWheelZoomEnabled_ = true;

	private:
		/// <summary>
		/// 追従カメラの更新処理
		/// </summary>
		void UpdateFollowCamera();

		/// <summary>
		/// 固定オフセット型カメラの処理 
		/// </summary>
		void FollowFixedOffset();

		/// <summary>
		/// スムージング追従型カメラの処理 
		/// </summary>
		void FollowInterpolated();

		/// <summary>
		/// 回転可能型カメラの処理 
		/// </summary>
		void FollowOrbiting();
		void FollowLockOn();

		/// <summary>
		/// 衝突回避型カメラの処理 
		/// </summary>
		void FollowCollisionAvoidance();

		/// <summary>
		/// 上からの見下ろし追従カメラの処理
		/// </summary>
		void FollowTopDown();
	};
}
