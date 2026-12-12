#pragma once
///===Include===///
// エンジン
#include "Engine/Core/ComPtr.h"
// ImGui
#ifdef USE_IMGUI
// 外部ライブラリ・Windows SDK
#include <imgui.h>
#include <imgui_impl_dx12.h>
#include <imgui_impl_win32.h>
#endif // USE_IMGUI

namespace MiiEngine {
	/// ===前方宣言=== ///
	class WinApp;
	class DXCommon;
	class SRVManager;
	class SceneView;

	///=====================================================///
	/// ImGuiManager
	///=====================================================///
	class ImGuiManager {
	public:
		/// <summary>
		/// ImGui 管理クラスを初期化前の状態にする。
		/// </summary>
		ImGuiManager();

		/// <summary>
		/// ImGui 管理クラスを破棄する。
		/// </summary>
		~ImGuiManager();

		/// <summary>
		/// ImGui と Win32・Direct3D 12 のバックエンドを初期化し、日本語フォントを用意する。
		/// </summary>
		/// <param name="winApp">ウィンドウやアプリケーション固有の設定・状態を管理する WinApp オブジェクトへのポインタ。</param>
		/// <param name="dxCommon">DirectX に関連する共通リソースや初期化処理を管理する DXCommon オブジェクトへのポインタ。</param>
		/// <param name="srvManager">シェーダーリソースビュー（SRV）などのリソース管理を行う SRVManager オブジェクトへのポインタ。</param>
		void Initialize(WinApp* winApp, DXCommon* dxCommon, SRVManager* srvManager);

		/// <summary>
		/// ImGui の描画バックエンドとコンテキストを終了する。
		/// </summary>
		void Finalize();

		/// <summary>
		/// ImGui のフレームを開始し、ドッキング領域を用意する。
		/// </summary>
		void Begin();

		/// <summary>
		/// ImGui の描画データを生成し、Direct3D 12 のコマンドリストに描画を記録する。
		/// </summary>
		void End();

		/// <summary>
		/// 登録済みのシーンビューの UI を描画する。
		/// </summary>
		void Draw();

	public: ///===Setter===///
		// ImGui で描画するシーンビューへのポインターを設定する。
		void SetSceneView(SceneView* sceneView);

	private: ///===メンバ変数===///
		WinApp* winApp_ = nullptr;
		DXCommon* dxCommon_ = nullptr;
		SRVManager* srvManager_ = nullptr;
		SceneView* sceneView_ = nullptr;

	private: ///===メンバ関数===///
		/// <summary>
		/// ビューポート全体にメニュー付きのドッキングウィンドウを描く。
		/// </summary>
		void DrawMainDockWindow();

		/// <summary>
		/// ファイル操作と編集のメニュー項目を表示する。
		/// </summary>
		void MenuBar();
	};
}
