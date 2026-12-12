///===Include===///
// 対応するヘッダー
#include "Mouse.h"
// Engine
#include "Engine/Core/WinApp.h"
// 関連ヘッダー
#include "InputCommon.h"
// c++
#include <cassert>
#include <algorithm>
// Math
#include <Math/sMath.h>

namespace MiiEngine {
	///-------------------------------------------///
	/// マウス移動のデッドゾーンを設定
	///-------------------------------------------///
	void Mouse::SetDeadzone(LONG deadzone) {
		deadzone_ = std::max<LONG>(0, deadzone);
	}

	///-------------------------------------------///
	/// マウス移動の感度を設定
	///-------------------------------------------///
	void Mouse::SetSensitivity(float sensitivity) {
		sensitivity_ = std::isfinite(sensitivity) ? (std::max)(0.0f, sensitivity) : 1.0f;
	}

	///-------------------------------------------///
	/// マウスカーソルの位置を取得（スクリーン座標系）
	///-------------------------------------------///
	POINT Mouse::GetMouseCursorPosition() const {
		POINT cursorPosition{};
		if (GetCursorPos(&cursorPosition)) {
			// スクリーン座標からクライアント座標へ変換
			if (ScreenToClient(winApp_->GetHwnd(), &cursorPosition)) {
				return cursorPosition; // マウスカーソルのクライアント座標を返す
			}
		}
		return { -1, -1 }; // 失敗した場合のデフォルト値
	}

	///-------------------------------------------///
	/// マウス移動のデッドゾーンを取得
	///-------------------------------------------///
	LONG Mouse::GetDeadzone() const {return deadzone_;}

	///-------------------------------------------///
	/// マウス移動の感度を取得
	///-------------------------------------------///
	float Mouse::GetSensitivity() const { return sensitivity_; }

	///-------------------------------------------///
	/// マウスのX軸移動量を取得
	///-------------------------------------------///
	LONG Mouse::GetMouseDeltaX() const {
		// デッドゾーン適用後の移動量に感度を乗算して返す
		return std::abs(mouseState_.lX) <= deadzone_ ? 0 : static_cast<LONG>(mouseState_.lX * sensitivity_);
	}

	///-------------------------------------------///
	/// マウスのY軸移動量を取得
	///-------------------------------------------///
	LONG Mouse::GetMouseDeltaY() const {
		// デッドゾーン適用後の移動量に感度を乗算して返す
		return std::abs(mouseState_.lY) <= deadzone_ ? 0 : static_cast<LONG>(mouseState_.lY * sensitivity_);
	}

	///-------------------------------------------///
	/// マウスのスクロール量を取得
	///-------------------------------------------///
	LONG Mouse::GetMouseDeltaScroll() const {
		// マウスのスクロール量を返す
		return mouseState_.lZ;
	}

	///-------------------------------------------///
	/// デストラクタ
	///-------------------------------------------///
	Mouse::~Mouse() {
#ifdef NDEBUG
		ReleaseCursorClip();
#endif // NDEBUG
		if (mouse_) {
			mouse_->Unacquire();
		}
	}

	///-------------------------------------------///
	/// 初期化
	///-------------------------------------------///
	void Mouse::Initialize(WinApp* winApp, IDirectInput8* input) {
		HRESULT hr;
		winApp_ = winApp;

		// マウスデバイスの生成
		hr = input->CreateDevice(GUID_SysMouse, &mouse_, nullptr);
		assert(SUCCEEDED(hr));

		// 入力データ形式のセット
		hr = mouse_->SetDataFormat(&c_dfDIMouse);
		assert(SUCCEEDED(hr));

		// 排他的制御レベルのセット
		hr = mouse_->SetCooperativeLevel(winApp_->GetHwnd(), DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
		assert(SUCCEEDED(hr));

		// マウスカーソル表示の有無
#ifdef _DEBUG
		ShowCursor(true);
#else
		ShowCursor(false);
#endif // _DEBUG
	}

	///-------------------------------------------///
	/// 更新
	///-------------------------------------------///
	void Mouse::Update() {
#ifdef NDEBUG
		UpdateCursorClip();
#endif // NDEBUG

		// 前回の入力を保持
		preMouseState_ = mouseState_;

		// フォーカスを失った場合などに、前回の入力を残さない。
		if (FAILED(mouse_->Acquire()) || FAILED(mouse_->GetDeviceState(sizeof(DIMOUSESTATE), &mouseState_))) {
			mouseState_ = {};
		}
	}

#ifdef NDEBUG
	///-------------------------------------------///
	/// ゲームウィンドウのクライアント領域にカーソルを制限
	///-------------------------------------------///
	void Mouse::UpdateCursorClip() {
		// ウィンドウが前面にあるか確認し、カーソルの拘束範囲を更新する。
		const HWND hwnd = winApp_->GetHwnd();
		RECT clientRect{};
		if (GetForegroundWindow() != hwnd || IsIconic(hwnd) ||
			!GetClientRect(hwnd, &clientRect) || IsRectEmpty(&clientRect)) {
			ReleaseCursorClip();
			return;
		}

		POINT topLeft{ clientRect.left, clientRect.top };
		POINT bottomRight{ clientRect.right, clientRect.bottom };
		if (!ClientToScreen(hwnd, &topLeft) || !ClientToScreen(hwnd, &bottomRight)) {
			ReleaseCursorClip();
			return;
		}

		const RECT screenRect{ topLeft.x, topLeft.y, bottomRight.x, bottomRight.y };
		if (ClipCursor(&screenRect)) {
			cursorClipped_ = true;
		}
	}

	///-------------------------------------------///
	/// カーソルの移動制限を解除
	///-------------------------------------------///
	void Mouse::ReleaseCursorClip() {
		if (cursorClipped_ && ClipCursor(nullptr)) {
			cursorClipped_ = false;
		}
	}
#endif // NDEBUG

	///-------------------------------------------///
	/// マウスの押下チェック
	///-------------------------------------------///
	bool Mouse::PushMouseButton(MouseButtonType button) const {
		// マウスボタンが押されている場合にtrueを返す
		return (mouseState_.rgbButtons[static_cast<int>(button)] & 0x80) != 0;
	}

	///-------------------------------------------///
	/// マウスのトリガーチェック
	///-------------------------------------------///
	bool Mouse::TriggerMouseButton(MouseButtonType button) const {
		// マウスボタンがトリガー（押された瞬間）の場合にtrueを返す
		return (mouseState_.rgbButtons[static_cast<int>(button)] & 0x80) &&
			!(preMouseState_.rgbButtons[static_cast<int>(button)] & 0x80);
	}

	///-------------------------------------------///
	/// マウスのリリースチェック
	///-------------------------------------------///
	bool Mouse::ReleaseMouseButton(MouseButtonType button) const {
		return !(mouseState_.rgbButtons[static_cast<int>(button)] & 0x80) &&
			(preMouseState_.rgbButtons[static_cast<int>(button)] & 0x80);
	}
}
