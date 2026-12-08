#include "NormalCamera.h"

namespace MiiEngine {
	///-------------------------------------------///
	/// カメラ共通の設定と行列を初期化し、通常カメラの種別を設定する
	///-------------------------------------------///
	void NormalCamera::Initialize() {
		// 基底クラスの初期化を呼ぶ
		CameraCommon::Initialize();

		// CameraType
		cameraType_ = CameraType::Normal;
	}

	///-------------------------------------------///
	/// 通常カメラのシェイクと描画用の行列を更新する
	///-------------------------------------------///
	void NormalCamera::Update() {
		// 基底クラスの更新を呼ぶ
		CameraCommon::Update();
	}

	///-------------------------------------------///
	/// カメラ共通の位置・回転・投影パラメータの編集欄を表示する
	///-------------------------------------------///
	void NormalCamera::ImGuiUpdate() {
		// 基底クラスのImGui更新を呼ぶ
		CameraCommon::ImGuiUpdate();
	}

	///-------------------------------------------///
	/// カメラ共通のデバッグ入力で回転と移動を行う
	///-------------------------------------------///
	void NormalCamera::DebugUpdate() {
		// 基底クラスのデバッグ更新を呼ぶ
		CameraCommon::DebugUpdate();
	}
}
