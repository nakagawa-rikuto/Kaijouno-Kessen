#pragma once
///===Include===///
// 関連ヘッダー
#include "Base/CameraCommon.h"
// C++ 標準ライブラリ
#include <optional>

namespace MiiEngine {
	/// === カメラの種類を表す列挙型 === ///
	enum class FollowCameraType {
		FixedOffset,        // 固定オフセット型（一定のオフセット距離で追従）
		Interpolated,       // スムージング追従型（補間で滑らかに追従）
		Orbiting,           // 回転可能型（対象の周りを回るカメラ）
		CollisionAvoidance, // 衝突回避用（現在は追従位置の計算を行う）
		TopDown,           // 上からの視点
	};

	///=====================================================///
	/// 追従カメラクラス
	///=====================================================///
	class FollowCamera : public CameraCommon {
	public:
		/// <summary>
		/// 追従対象を登録する前の状態と追従用の初期設定を用意する。
		/// </summary>
		FollowCamera() = default;

		/// <summary>
		/// 追従対象の位置と回転への参照を解除する。
		/// </summary>
		~FollowCamera() override;

		/// <summary>
		/// カメラ共通の設定と行列を初期化し、追従カメラの種別を設定する。
		/// </summary>
		void Initialize() override;

		/// <summary>
		/// 有効な追従を処理し、シェイクと描画用の行列を更新する。
		/// </summary>
		void Update() override;

		/// <summary>
		/// 追従オフセット・補間係数と共通のカメラ設定を表示する。
		/// </summary>
		void ImGuiUpdate() override;

		/// <summary>
		/// 回転追従中のマウス入力を周回・パン・ズームに反映する。
		/// </summary>
		void DebugUpdate() override;

	public: ///===Setter===///
		// 追従位置を計算する方式を切り替える。
		void SetFollowCamera(FollowCameraType type);
		// 追従対象の位置と回転を参照するためのポインターを設定する。
		void SetTarget(Vector3* position, Quaternion* rotation);
		// 注視点の設定または解除を行い、新しくロックオンしたときの方位を記録する。
		void SetLockOnTarget(const std::optional<Vector3>& position);
		// 通常の追従に使う基準オフセットを設定する。
		void SetOffset(const Vector3& offset);
		// 回転追従で使う基準オフセットを設定する。
		void SetOrbitingOffset(const Vector3& offset);
		// 追従位置の補間係数を設定する。
		void SetFollowSpeed(float speed);
		// 追従時の回転の補間係数を設定する。
		void SetLerpSpeed(float speed);
		// 回転追従や見下ろし追従に使うスティック入力を保存する。
		void SetStick(const Vector2& stickValue);
		// 追従対象に合わせてカメラを更新するか設定する。
		void SetFollowEnabled(bool enabled);
		// デバッグ操作中のホイールズームの有効・無効を設定する。
		void SetDebugWheelZoomEnabled(bool enabled);

	public: ///===Getter===///
		// 追従処理が保持するオフセットを返す。
		const Vector3& GetOffset() const;
		// 回転追従で回転を適用する前の基準オフセットを返す。
		const Vector3& GetOrbitingOffset() const;
		// ロックオンの注視点が設定されているかを返す。
		bool HasLockOnTarget() const;
		// 現在のロックオンの注視点への参照を返す。
		const std::optional<Vector3>& GetLockOnTarget() const;

	private: ///===メンバ変数===///
		// 回転追従とロックオン中に保つカメラの最低高度
		static constexpr float kMinCameraHeight_ = 0.5f;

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

	private: ///===メンバ関数===///
		/// <summary>
		/// 選択した追従方式に対応する更新処理を呼び出す。
		/// </summary>
		void UpdateFollowCamera();

		/// <summary>
		/// 対象のヨーでオフセットを回し、カメラの位置と向きを補間する。
		/// </summary>
		void FollowFixedOffset();

		/// <summary>
		/// 対象の回転をオフセットに反映し、目標位置へカメラを補間する。
		/// </summary>
		void FollowInterpolated();

		/// <summary>
		/// スティック入力またはロックオンに応じて対象の周りのカメラ位置と向きを更新する。
		/// </summary>
		void FollowOrbiting();

		/// <summary>
		/// 追従対象とロックオンの注視点が画面に収まるよう位置と向きを調整する。
		/// </summary>
		void FollowLockOn();

		/// <summary>
		/// 対象の回転を使って追従位置と向きを決める。
		/// </summary>
		void FollowCollisionAvoidance();

		/// <summary>
		/// スティック方向に応じた見下ろし位置を求め、現在位置から補間する。
		/// </summary>
		void FollowTopDown();
	};
}
