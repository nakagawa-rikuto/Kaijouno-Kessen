#pragma once
///===Include===///
// Engine
#include "Engine/Core/ComPtr.h"
#include "Engine/DataInfo/InputData.h"
// 数学
#include "Math/Vector2.h"
// c++
#include <cstdint>
#include <map>
#include <cmath>

namespace MiiEngine {
    ///=====================================================///
    ///	コントローラー
    ///=====================================================///
    class Controller {
    public:
        /// <summary>
        /// コンストラクタ。
        /// </summary>
        Controller() = default;

        /// <summary>
        /// デストラクタ
        /// </summary>
        ~Controller();

        /// <summary>
        /// 初期化処理
        /// </summary>
        void Initialize();

        /// <summary>
        /// 更新処理
        /// </summary>
        void Update();

        /// <summary>
        /// コントローラーの押下チェック
        /// </summary>
        /// <param name="stickNo">コントローラーの番号</param>
        /// <param name="button">ボタンの種類</param>
        /// <returns>フラグを返す</returns>
        bool PushButton(int stickNo, ControllerButtonType button) const;

        /// <summary>
        /// ボタンを押した瞬間　対応済み
        /// </summary>
        bool TriggerButton(int stickNo, ControllerButtonType button) const;

        /// <summary>
        /// ボタンを離した瞬間 対応済み
        /// </summary>
        bool ReleaseButton(int stickNo, ControllerButtonType button) const;

        /// <summary>
        /// スティックのはじき（ Flick ）を検出する関数
        /// </summary>
        /// <param name="stickNo">コントローラーの番号</param>
        /// <param name="threshold">はじきを感知する大きさ</param>
        /// <returns>フラグを返す</returns>
        bool FlickLeftStick(int stickNo, float threshold = 0.7f) const;

        /// <summary>
        /// 右スティック
        /// </summary>
        bool FlickRightStick(int stickNo, float threshold = 0.7f) const;

    public: ///===Setter===///
		// デッドゾーンの変更
		void SetStickDeadzone(float deadzone);

    public: ///===Getter===///
        // コントローラーのスティックを取得
        bool GetJoystickState(int stickNo, XINPUT_STATE& out) const;
        // 指定したコントローラーの前フレームの入力状態を取得する。
        bool GetJoystickStatePrevious(int stickNo, XINPUT_STATE& out) const;
        // コントローラースティックの取得 XInput
        bool GetJoystickState(int stickNo, DIJOYSTATE2& out) const;
        // 指定したコントローラーの前フレームの入力状態を取得する。
        bool GetJoystickStatePrevious(int stickNo, DIJOYSTATE2& out) const;
        // ボタンの押し込み量を取得
        float GetTriggerValue(int stickNo, ControllerButtonType button) const;
        // スティックの状況を取得
        Vector2 GetLeftStickState(int stickNo) const;
        // 右スティックの状況を取得
        Vector2 GetRightStickState(int stickNo) const;
        // 指定スティックの値を取得 対応済み
        float GetStickValue(int stickNo, ControllerValueType valueType) const;
        // スティックの前フレーム状態を取得する関数
        Vector2 GetLeftStickStatePrevious(int stickNo) const;
        // 右スティック
        Vector2 GetRightStickStatePrevious(int stickNo) const;

    private: ///===メンバ変数===///
        float NORMALIZE_RANGE = 32768.0f; // XInputのスティック最大値
        float TRIGGER_THRESHOLD = 128.0f; // トリガーボタン判定のしきい値
        float DEADZONE = 0.15f; // スティックのデッドゾーン（15%）

        // XInput 対応用
        XINPUT_STATE currentState_[XUSER_MAX_COUNT]{};
        XINPUT_STATE previousState_[XUSER_MAX_COUNT]{};

        // DirectInput 対応用
        DIJOYSTATE2 currentDIState_[XUSER_MAX_COUNT]{};
        DIJOYSTATE2 previousDIState_[XUSER_MAX_COUNT]{};

        std::map<ControllerButtonType, std::pair<WORD, int>> buttonMapping_;

    private: ///===メンバ関数===///
        /// <summary>
        /// 指定したボタンの XInput / DirectInput マッピングを取得
        /// </summary>
        /// <param name="button">ボタンの種類</param>
        /// <returns>ペアを返す</returns>
        std::pair<WORD, int> ConvertToButton(ControllerButtonType button) const;
    };
}

