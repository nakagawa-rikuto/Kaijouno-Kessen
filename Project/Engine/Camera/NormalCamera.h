#pragma once
///===Include===///
// 関連ヘッダー
#include "Base/CameraCommon.h"

namespace MiiEngine {
	///=====================================================///
	/// 通常カメラ
	///=====================================================///
	class NormalCamera : public CameraCommon {
	public:
		/// <summary>
		/// 通常カメラを初期化前の状態にする。
		/// </summary>
		NormalCamera() = default;

		/// <summary>
		/// 基底クラスの処理で通常カメラを破棄する。
		/// </summary>
		~NormalCamera() = default;

		/// <summary>
		/// カメラ共通の設定と行列を初期化し、通常カメラの種別を設定する。
		/// </summary>
		void Initialize() override;

		/// <summary>
		/// 通常カメラのシェイクと描画用の行列を更新する。
		/// </summary>
		void Update() override;

		/// <summary>
		/// カメラ共通の位置・回転・投影パラメータの編集欄を表示する。
		/// </summary>
		void ImGuiUpdate() override;

		/// <summary>
		/// カメラ共通のデバッグ入力で回転と移動を行う。
		/// </summary>
		void DebugUpdate() override;
	};
}
