#pragma once
///===Include===///
// Engine
#include "Engine/Core/ComPtr.h"
#include "Engine/DataInfo/InputData.h"

namespace MiiEngine {
	/// ===前方宣言=== ///
	class WinApp;

	///=====================================================///
	/// マウス
	///=====================================================///
	class Mouse {
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		Mouse() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		~Mouse();

		/// <summary>
		/// 初期化処理
		/// </summary>
		/// <param name="winApp">class WinApp</param>
		/// <param name="input">DirectInput</param>
		void Initialize(WinApp* winApp, IDirectInput8* input);

		/// <summary>
		/// 更新処理
		/// </summary>
		void Update();

		/// <summary>
		/// マウスボタンの押下をチェック
		/// </summary>
		/// <param name="button">マウスボタンの場所</param>
		/// <returns>フラグを返す</returns>
		bool PushMouseButton(MouseButtonType button) const;

		/// <summary>
		/// マウスボタンのトリガーをチェック
		/// </summary>
		/// <param name="button">マウスボタンの種類</param>
		/// <returns>フラグを返す</returns>
		bool TriggerMouseButton(MouseButtonType button) const;

		/// <summary>
		/// マウスボタンのリリースをチェック
		/// </summary>
		/// <param name="button">マウスボタンの種類</param>
		/// <returns>フラグを返す</returns>
		bool ReleaseMouseButton(MouseButtonType button) const;

	public: ///===Setter===///
		// マウス移動のデッドゾーンを設定
		void SetDeadzone(LONG deadzone);
		// マウス移動の感度を設定
		void SetSensitivity(float sensitivity);

	public: ///===Getter===///
		// マウスカーソルの位置を取得（スクリーン座標系）
		POINT GetMouseCursorPosition() const;
		// マウス移動のデッドゾーンを取得
		LONG GetDeadzone() const;
		// マウス移動の感度を取得
		float GetSensitivity() const;
		// マウスのx軸を移動量を取得
		LONG GetMouseDeltaX() const;
		// マウスのY軸を移動量を取得
		LONG GetMouseDeltaY() const;
		// マウスのスクロール量を取得
		LONG GetMouseDeltaScroll() const;

	private: ///===メンバ変数===///

		WinApp* winApp_ = nullptr;
		// マウス用のDirectInputデバイス
		ComPtr<IDirectInputDevice8> mouse_;
		// 現在のマウスの状態
		DIMOUSESTATE mouseState_ = {};
		// 前フレームのマウスの状態
		DIMOUSESTATE preMouseState_ = {};
		// デッドゾーン
		LONG deadzone_ = 0;
		// 感度
		float sensitivity_ = 0.005f / 0.1f;


#ifdef NDEBUG
		bool cursorClipped_ = false;

	private: ///===メンバ関数===///
		/// <summary>
		/// ゲームウィンドウのクライアント領域にカーソルを制限
		/// </summary>
		void UpdateCursorClip();

		/// <summary>
		/// カーソルの移動制限を解除
		/// </summary>
		void ReleaseCursorClip();
		
#endif // NDEBUG

		
	};
}

