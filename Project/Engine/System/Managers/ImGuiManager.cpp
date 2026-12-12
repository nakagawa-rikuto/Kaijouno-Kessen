///===Include===///
// 対応するヘッダー
#include "ImGuiManager.h"
// Engine
#include "Engine/Core/WinApp.h"
#include "Engine/Core/DXCommon.h"
#include "Engine/System/Managers/SRVManager.h"
#include "Engine/System/ImGui/SceneView.h"
// c++
#include <cassert>

namespace MiiEngine {
	///-------------------------------------------///
	/// ImGui 管理クラスを初期化前の状態にする
	///-------------------------------------------///
	ImGuiManager::ImGuiManager() = default;

	///-------------------------------------------///
	/// ImGui 管理クラスを破棄する
	///-------------------------------------------///
	ImGuiManager::~ImGuiManager() = default;

	///-------------------------------------------///
	/// ImGui で描画するシーンビューへのポインターを設定する
	///-------------------------------------------///
	void ImGuiManager::SetSceneView(SceneView* sceneView) { sceneView_ = sceneView; }

	///-------------------------------------------///
	/// ImGui と Win32・Direct3D 12 のバックエンドを初期化し、日本語フォントを用意する
	///-------------------------------------------///
	void ImGuiManager::Initialize(WinApp* winApp, DXCommon* dxCommon, SRVManager* srvManager) {
		assert(winApp);
		assert(dxCommon);
		assert(srvManager);

		// Win32 ウィンドウと Direct3D 12、SRV 管理への参照を保存する。
		winApp_ = winApp;
		dxCommon_ = dxCommon;
		srvManager_ = srvManager;

#ifdef USE_IMGUI
		// ImGui のコンテキストと各描画バックエンドを作る。
		IMGUI_CHECKVERSION(); //　バージョンチェック
		ImGui::CreateContext(); // コンテキストの生成
		ImGui::StyleColorsDark(); // スタイルの設定
		ImGui_ImplWin32_Init(winApp_->GetHwnd()); // Win32用の初期化
		ImGui_ImplDX12_Init( // DirectX12用の初期化
			dxCommon_->GetDevice(),
			static_cast<int>(dxCommon_->GetBackBufferCount()),
			DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,
			srvManager_->GetDescriptorHeap(),
			srvManager_->GetDescriptorHeap()->GetCPUDescriptorHandleForHeapStart(),
			srvManager_->GetDescriptorHeap()->GetGPUDescriptorHandleForHeapStart());

		ImGuiIO& io = ImGui::GetIO();
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable; // ドッキングを有効にする

		// 日本語フォントの描画設定とグリフ範囲を指定する。
		ImFontConfig fontConfig;
		fontConfig.MergeMode = false;
		fontConfig.OversampleH = 1;
		fontConfig.OversampleV = 1;
		fontConfig.PixelSnapH = true;

		// 日本語グリフの範囲を指定
		io.Fonts->AddFontFromFileTTF(
			"Resource/Fonts/JNRfont_n.ttf",
			16.0f,
			&fontConfig,
			io.Fonts->GetGlyphRangesJapanese()
		);

		// フォントアトラスのビルド
		io.Fonts->Build();
#endif // USE_IMGUI
	}

	///-------------------------------------------///
	/// ImGui の描画バックエンドとコンテキストを終了する
	///-------------------------------------------///
	void ImGuiManager::Finalize() {
#ifdef USE_IMGUI
		// Direct3D 12 と Win32 のバックエンドを終了してからコンテキストを解放する。
		ImGui_ImplDX12_Shutdown();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
#endif // USE_IMGUI
	}

	///-------------------------------------------///
	/// ImGui のフレームを開始し、ドッキング領域を用意する
	///-------------------------------------------///
	void ImGuiManager::Begin() {
#ifdef USE_IMGUI
		// フレームの先頭でImGuiに、ここからフレームが始まる旨を告げる
		ImGui_ImplDX12_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();

		// ドッキング設定
		ImGui::DockSpaceOverViewport(ImGui::GetMainViewport()->ID, ImGui::GetMainViewport(), ImGuiDockNodeFlags_None);

#endif // USE_IMGUI
	}

	///-------------------------------------------///
	/// ImGui の描画データを生成し、Direct3D 12 のコマンドリストに描画を記録する
	///-------------------------------------------///
	void ImGuiManager::End() {
#ifdef USE_IMGUI
		// 描画用のDescriptorHeapの設定
		ComPtr<ID3D12GraphicsCommandList> commandList = dxCommon_->GetCommandList();

		// UI の描画データを生成する。
		ImGui::Render();

		// SRV のヒープを設定し、Direct3D 12 で UI の描画コマンドを記録する。
		srvManager_->PreDraw();
		ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList.Get());
#endif // USE_IMGUI
	}

	///-------------------------------------------///
	/// 登録済みのシーンビューの UI を描画する
	///-------------------------------------------///
	void ImGuiManager::Draw() {
#ifdef USE_IMGUI
		// 各ウィンドウを描画
		if (sceneView_) {
			sceneView_->Draw();
		}
#endif // USE_IMGUI
	}

	///-------------------------------------------///
	/// ビューポート全体にメニュー付きのドッキングウィンドウを描く
	///-------------------------------------------///
	void ImGuiManager::DrawMainDockWindow() {
#ifdef USE_IMGUI
		// ドッキング用のウィンドウをメインビューポートに合わせる。
		ImGuiViewport* viewport = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos(viewport->Pos);
		ImGui::SetNextWindowSize(viewport->Size);
		ImGui::SetNextWindowViewport(viewport->ID);

		ImGuiWindowFlags window_flags =
			ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoCollapse |
			ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoBringToFrontOnFocus |
			ImGuiWindowFlags_NoNavFocus |
			ImGuiWindowFlags_MenuBar;

		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::Begin("DockSpace Window", nullptr, window_flags);
		ImGui::PopStyleVar(2);

		MenuBar();

		ImGui::DockSpaceOverViewport(ImGui::GetMainViewport()->ID, ImGui::GetMainViewport(), ImGuiDockNodeFlags_None);
		ImGui::End();

		// 各ウィンドウを描画
		if (sceneView_) sceneView_->Draw();
#endif // USE_IMGUI
	}

	///-------------------------------------------///
	/// ファイル操作と編集のメニュー項目を表示する
	///-------------------------------------------///
	void ImGuiManager::MenuBar() {
#ifdef USE_IMGUI
		// メニュー項目への操作をデバッグ表示に反映する。
		if (ImGui::BeginMenuBar()) {
			if (ImGui::BeginMenu("File")) {
				ImGui::MenuItem("Open", "Ctrl+O");
				ImGui::MenuItem("Save", "Ctrl+S");
				ImGui::EndMenu();
			}
			if (ImGui::BeginMenu("Edit")) {
				ImGui::MenuItem("Undo", "Ctrl+Z");
				ImGui::MenuItem("Redo", "Ctrl+Y");
				ImGui::EndMenu();
			}
			ImGui::EndMenuBar();
		}
#endif // USE_IMGUI
	}
}
