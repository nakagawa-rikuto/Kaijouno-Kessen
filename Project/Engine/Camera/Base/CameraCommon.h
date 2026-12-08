#pragma once
/// ===Include=== ///
// CData
#include "Engine/DataInfo/CData.h"
// CameraData
#include "Engine/DataInfo/CameraData.h"

#include <optional>
#include <random>

namespace MiiEngine {
	///=====================================================///
	/// カメラ基底クラス
	///=====================================================///
	class CameraCommon {
	public:
		/// <summary>
		/// カメラ共通のデータを初期化前の状態にする。
		/// </summary>
		CameraCommon() = default;

		/// <summary>
		/// カメラの派生オブジェクトを基底クラス経由で破棄する。
		/// </summary>
		virtual ~CameraCommon() = default;

		/// <summary>
		/// カメラの姿勢と透視投影の初期値を設定し、行列を作る。
		/// </summary>
		virtual void Initialize();

		/// <summary>
		/// シェイクを進め、現在の姿勢と投影の設定から行列を更新する。
		/// </summary>
		virtual void Update();

		/// <summary>
		/// カメラの位置・回転と投影パラメータを編集する ImGui 欄を表示する。
		/// </summary>
		virtual void ImGuiUpdate();

		/// <summary>
		/// マウスとキーボードのデバッグ入力を、カメラの回転と移動に反映する。
		/// </summary>
		virtual void DebugUpdate();

		/// <summary>
		/// シェイクの強さ・時間・周波数を設定し、初期位相を決める。
		/// </summary>
		/// <param name="intensity">シェイクの強さ。値が大きいほど振動が大きくなる。</param>
		/// <param name="duration">シェイクの継続時間（秒）。</param>
		/// <param name="frequency">シェイクの周波数（1秒あたりの振動回数）。省略時の既定値は 10.0f。</param>
		void StartShake(float intensity, float duration, float frequency = 10.0f);

		/// <summary>
		/// シェイクを終了し、経過時間と位置の揺れをリセットする。
		/// </summary>
		void StopShake();

	public:/// ===Getter=== ///
		/// <summary>
		/// シェイクを反映したカメラのワールド行列を返す。
		/// </summary>
		const Matrix4x4& GetWorldMatrix() const;

		/// <summary>
		/// ワールド座標をカメラ座標へ変換するビュー行列を返す。
		/// </summary>
		const Matrix4x4& GetViewMatrix() const;

		/// <summary>
		/// 現在の透視投影行列を返す。
		/// </summary>
		const Matrix4x4& GetProjectionMatrix() const;

		/// <summary>
		/// ビュー行列と投影行列の積を返す。
		/// </summary>
		const Matrix4x4& GetViewProjectionMatrix() const;

		/// <summary>
		/// シェイクを加える前のカメラの基準位置を返す。
		/// </summary>
		const Vector3& GetTranslate() const;

		/// <summary>
		/// カメラの回転をクォータニオンで返す。
		/// </summary>
		const Quaternion& GetRotate() const;

	public:/// ===Setter=== ///
		/// <summary>
		/// カメラの基準位置を設定する。
		/// </summary>
		void SetTranslate(const Vector3& translate);

		/// <summary>
		/// カメラの回転を設定する。
		/// </summary>
		void SetRotate(const Quaternion& rotate);

		/// <summary>
		/// 透視投影に使う垂直視野角をラジアンで設定する。
		/// </summary>
		void SetForY(const float& forY);

		/// <summary>
		/// 透視投影に使う画面の横幅と高さの比を設定する。
		/// </summary>
		void SetAspectRatio(const float& aspect);

		/// <summary>
		/// 透視投影の手前側のクリップ距離を設定する。
		/// </summary>
		void SetNearClip(const float& nearClip);

		/// <summary>
		/// 透視投影の奥側のクリップ距離を設定する。
		/// </summary>
		void SetFarClip(const float& farClip);

	protected:/// ===変数=== ///
		// Transform
		QuaternionTransform transform_;

		// Type
		CameraType cameraType_ = CameraType::Normal;

	private: /// ===メンバ変数=== ///
		/// ===ビュー行列データ=== ///
		Matrix4x4 worldMatrix_;
		Matrix4x4 viewMatrix_;

		/// ===プロジェクション行列データ=== ///
		Matrix4x4 projectionMatrix_;
		float horizontalView_; // 透視投影に渡す垂直視野角（ラジアン）
		float aspect_;         // アスペクト比
		float nearClip_;       // ニアクリップ距離
		float farClip_;        // ファークリップ距離

		/// ===合成行列=== ///
		Matrix4x4 viewProjectionMatrix_;

		/// ===シェイク=== ///
		bool isShaking_ = false;        // シェイク中フラグ
		float shakeIntensity_ = 0.0f;   // シェイクの強度
		float shakeDuration_ = 0.0f;    // シェイクの継続時間
		float shakeTimer_ = 0.0f;       // シェイクのタイマー
		float shakeFrequency_ = 10.0f;  // シェイクの周波数
		Vector3 shakeOffset_;           // シェイクによるオフセット
		float shakeTimeOffset_;         // ランダムな位相オフセット
		std::optional<std::mt19937> shakeRandom_; // シェイクを初めて使うときに初期化する乱数生成器

	private:
		/// <summary>
		/// 基準位置に揺れを加え、ワールド・ビュー・投影・合成行列を作る。
		/// </summary>
		void UpdateMatrices();

		/// <summary>
		/// シェイクの経過時間に応じて減衰と揺らぎを加え、位置のずれを更新する。
		/// </summary>
		void UpdateShake();
	};
}
