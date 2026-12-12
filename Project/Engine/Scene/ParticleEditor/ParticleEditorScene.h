#pragma once
///===Include===///
// エンジン
#include "Engine/Scene/IScene.h"

#ifdef USE_IMGUI
// Editor
#include "Engine/System/Editor/Particle/ParticleEditor.h"
// Line
#include "application/Drawing/3d/Line.h"
#endif // USE_IMGUI

// c++
#include <memory>

namespace MiiEngine {
	///=====================================================///
	/// パーティクルエディターシーン
	///=====================================================///
	class ParticleEditorScene : public IScene {
	public:
		/// <summary>
		/// パーティクル編集シーンを初期化前の状態にする。
		/// </summary>
		ParticleEditorScene() = default;

		/// <summary>
		/// エディターとシーン専用の表示リソースを解放する。
		/// </summary>
		~ParticleEditorScene();

		/// <summary>
		/// シーンとプレビュー用カメラ、パーティクルエディターを初期化する。
		/// </summary>
		void Initialize() override;

		/// <summary>
		/// 編集プレビューとカメラを更新し、エディターの各ウィンドウを表示する。
		/// </summary>
		void Update() override;

		/// <summary>
		/// 編集用グリッドとパーティクルのプレビューを描画する。
		/// </summary>
		void Draw() override;

	private: ///===メンバ変数===///
#ifdef USE_IMGUI
		/// ===Line=== ///
		std::unique_ptr<Line> line_;
		/// ===エディター=== ///
		std::unique_ptr<ParticleEditor> particleEditor_;

		/// ===エディター設定=== ///
		bool showHelp_ = false;              // ヘルプ表示フラグ
		bool showStats_ = true;              // 統計情報表示フラグ
		bool showGrid_ = true;               // グリッド表示フラグ

		/// ===カメラ制御=== ///
		Vector3 cameraPosition_ = { 0.0f, 5.0f, -10.0f };
		Quaternion cameraRotation_ = { 0.3f, 0.0f, 0.0f };
		float cameraSpeed_ = 0.1f;
		float cameraRotationSpeed_ = 0.02f;
	private: ///===メンバ関数===///
		/// <summary>
		/// エディターの表示切り替えとヘルプを開くメニューを表示する。
		/// </summary>
		void RenderMenuBar();

		/// <summary>
		/// パーティクルエディターの使い方を表示する。
		/// </summary>
		void RenderHelpWindow();

		/// <summary>
		/// フレームレート・パーティクル登録状況・カメラ情報を表示する。
		/// </summary>
		void RenderStatsWindow();

		/// <summary>
		/// カメラ調整欄と編集値をリセットする操作を表示する。
		/// </summary>
		void RenderCameraControl();
#endif // USE_IMGUI
	};
}
