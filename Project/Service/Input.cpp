#include "Input.h"
// c++
#include <cassert>
// Input
#include "Engine/System/Input/Keyboard.h"
#include "Engine/System/Input/Mouse.h"
#include "Engine/System/Input/Controller.h"
#include "Engine/System/Input/InputTracker.h"
// Locator
#include "Locator.h"

namespace Service {

	///-------------------------------------------/// 
	/// キーボード処理
	///-------------------------------------------///
	// キーの押下をチェック
	bool Input::PushKey(BYTE keyNum) {
		return Locator::GetKeyboard()->PushKey(keyNum);
	}
	// キーのトリガーをチェック
	bool Input::TriggerKey(BYTE keyNum) {
		return Locator::GetKeyboard()->TriggerKey(keyNum);
	}
	// キーのリリースをチェック
	bool Input::ReleaseKey(BYTE keyNum) {
		return Locator::GetKeyboard()->ReleaseKey(keyNum);
	}
	// いずれかのキー入力があるかどうかをチェック
	bool Input::HasAnyKeyInput() {
		return Locator::GetKeyboard()->HasAnyKeyInput();
	}
	// WASDキーの入力値を取得
	Vector2 Input::GetKeybordWASDValue() {
		return Locator::GetKeyboard()->GetKeybordWASDValue();
	}
	// 矢印キーの入力値を取得
	Vector2 Input::GetKeybordArrowValue() {
		return Locator::GetKeyboard()->GetKeybordArrowValue();
	}

	///-------------------------------------------/// 
	/// マウス処理
	///-------------------------------------------///
	// マウスの押下をチェック
	bool Input::PushMouse(MouseButtonType button) {
		return Locator::GetMouse()->PushMouseButton(button);
	}
	// マウスのトリガーをチェック
	bool Input::TriggerMouse(MouseButtonType button) {
		return Locator::GetMouse()->TriggerMouseButton(button);
	}
	// マウスのリリースをチェック
	bool Input::ReleaseMouse(MouseButtonType button) {
		return Locator::GetMouse()->ReleaseMouseButton(button);
	}
	// マウスカーソルの位置を取得（スクリーン座標系）
	POINT Input::GetMousePosition() {
		return Locator::GetMouse()->GetMouseCursorPosition();
	}
	// マウス移動のデッドゾーンを設定
	void Input::SetDeadzone(LONG deadzone) {
		Locator::GetMouse()->SetDeadzone(deadzone);
	}
	// マウス移動のデッドゾーンを取得
	LONG Input::GetDeadzone() {
		return Locator::GetMouse()->GetDeadzone();
	}
	// マウスの移動の感度を設定
	void Input::SetSensitivity(float sensitivity) {
		Locator::GetMouse()->SetSensitivity(sensitivity);
	}
	// マウスの移動の感度を取得
	float Input::GetSensitivity() {
		return Locator::GetMouse()->GetSensitivity();
	}
	// マウスのX軸移動量を取得
	LONG Input::GetMouseDeltaX() {
		return Locator::GetMouse()->GetMouseDeltaX();
	}
	// マウスのY軸移動量を取得
	LONG Input::GetMouseDeltaY() {
		return Locator::GetMouse()->GetMouseDeltaY();
	}
	// マウスのスクロール量を取得
	LONG Input::GetMouseDeltaScroll() {
		return Locator::GetMouse()->GetMouseDeltaScroll();
	}

	///-------------------------------------------/// 
	/// コントローラー処理
	///-------------------------------------------///
	// コントローラースティックの取得
	bool Input::GetJoystickState(int stickNo, XINPUT_STATE& out) {
		return Locator::GetController()->GetJoystickState(stickNo, out);
	}
	bool Input::GetJoystickStatePrevious(int stickNo, XINPUT_STATE& out) {
		return Locator::GetController()->GetJoystickStatePrevious(stickNo, out);
	}
	bool Input::GetJoystickState(int stickNo, DIJOYSTATE2& out) {
		return Locator::GetController()->GetJoystickState(stickNo, out);
	}
	bool Input::GetJoystickStatePrevious(int stickNo, DIJOYSTATE2& out) {
		return Locator::GetController()->GetJoystickStatePrevious(stickNo, out);
	}
	// コントローラーの押下チェック
	bool Input::PushButton(int stickNo, ControllerButtonType button) {
		return Locator::GetController()->PushButton(stickNo, button);
	}
	bool Input::TriggerButton(int stickNo, ControllerButtonType button) {
		return Locator::GetController()->TriggerButton(stickNo, button);
	}
	bool Input::ReleaseButton(int stickNo, ControllerButtonType button) {
		return Locator::GetController()->ReleaseButton(stickNo, button);
	}
	// ボタンの押し込み量を取得
	float Input::GetTriggerValue(int stickNo, ControllerButtonType button) {
		return Locator::GetController()->GetTriggerValue(stickNo, button);
	}
	// スティックの状況を取得
	Vector2 Input::GetLeftStickState(int stickNo) {
		return Locator::GetController()->GetLeftStickState(stickNo);
	}
	Vector2 Input::GetRightStickState(int stickNo) {
		return Locator::GetController()->GetRightStickState(stickNo);
	}
	float Input::GetStickValue(int stickNo, ControllerValueType valueType) {
		return Locator::GetController()->GetStickValue(stickNo, valueType);
	}
	// スティックの前フレーム状態を取得する関数
	Vector2 Input::GetLeftStickStatePrevious(int stickNo) {
		return Locator::GetController()->GetLeftStickStatePrevious(stickNo);
	}
	Vector2 Input::GetRightStickStatePrevious(int stickNo) {
		return Locator::GetController()->GetRightStickStatePrevious(stickNo);
	}
	// スティックのはじき（ Flick ）を検出する関数
	bool Input::FlickLeftStick(int stickNo, float threshold) {
		return Locator::GetController()->FlickLeftStick(stickNo, threshold);
	}
	bool Input::FlickRightStick(int stickNo, float threshold) {
		return Locator::GetController()->FlickRightStick(stickNo, threshold);
	}
	// スティックのデッドゾーンの設定
	void Input::SetStickDeadzone(float deadzone) {
		Locator::GetController()->SetStickDeadzone(deadzone);
	}

	// デバイスの種類を取得
	DeviceType Input::GetActiveDevice() {
		return Locator::GetInputTracker()->GetActiveDevice();
	}
	// デバイスが変更されたかどうかを取得
	bool Input::IsDeviceChanged() {
		return Locator::GetInputTracker()->IsDeviceChanged();
	}
}