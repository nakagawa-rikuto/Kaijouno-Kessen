#pragma once
#ifdef USE_IMGUI
///===Include===///
// 関連ヘッダー
#include "ParticleHistory.h"
// C++ 標準ライブラリ
#include <array>
#include <filesystem>
#include <memory>
#include <optional>

namespace MiiEngine {
	class ParticleGroup;

	class ParticleEditor {
	public:
		/// <summary>
		/// エディターを初期化前の状態にする。
		/// </summary>
		ParticleEditor();

		/// <summary>
		/// プレビューとエディターの編集データを解放する。
		/// </summary>
		~ParticleEditor();

		/// <summary>
		/// 初期エフェクトと編集履歴を用意する。
		/// </summary>
		void Initialize();

		/// <summary>
		/// プレビューの時間と発生位置を更新し、条件を満たす場合はループ再生する。
		/// </summary>
		void Update();

		/// <summary>
		/// エディターのウィンドウを描画し、ファイル操作と編集履歴を処理する。
		/// </summary>
		void Render();

		/// <summary>
		/// 表示中のエディターでプレビュー用の粒子を描画する。
		/// </summary>
		void DrawPreview();

		/// <summary>
		/// エディターの表示状態を反転する。
		/// </summary>
		void ToggleVisibility();

	public: ///===Setter===///
		// エディターの表示状態を設定する。
		void SetVisible(bool visible);

	public: ///===Getter===///
		// エディターが表示されているかを返す。
		bool IsVisible() const;

	private: ///===メンバ変数===///
		static constexpr const char* kSaveDirectory = "Resource/Json/Particles";
		ParticleEffectDefinition effect_;
		std::optional<ParticleEffectDefinition> original_;
		ParticleHistory history_;
		size_t selectedEmitter_ = 0;
		bool visible_ = false;
		bool pendingEdit_ = false;

		std::unique_ptr<ParticleGroup> preview_;
		Vector3 previewPosition_{};
		float previewTime_ = 0.0f;
		bool paused_ = false;
		bool loop_ = true;
		bool movingPreview_ = false;
		bool compareOriginal_ = false;

		std::array<char, 256> saveName_{};
		std::filesystem::path openedPath_;
		std::vector<std::filesystem::path> files_;
		std::string status_;
		bool error_ = false;

	private: ///===メンバ関数===///
		/// <summary>
		/// 新規エフェクトの既定値を設定し、選択と履歴を初期化する。
		/// </summary>
		void NewEffect();

		/// <summary>
		/// 保存フォルダーから JSON ファイルを列挙して名前順に並べる。
		/// </summary>
		void RefreshFiles();

		/// <summary>
		/// JSON からエフェクトを読み込み、旧形式の取り込みと編集状態の初期化を行う。
		/// </summary>
		void Load(const std::filesystem::path& path);

		/// <summary>
		/// 定義を検証し、一時ファイルを経由して JSON を保存する。
		/// </summary>
		void Save(bool overwrite = false);

		// 操作結果のメッセージとエラーの有無を記録する。
		void SetStatus(std::string text, bool error = false);

		/// <summary>
		/// 編集履歴を消し、現在の定義を履歴の起点として記録する。
		/// </summary>
		void ResetHistory();

		/// <summary>
		/// 現在選択している定義から、プレビュー用のグループを作り直す。
		/// </summary>
		void RestartPreview();

		/// <summary>
		/// エミッター一覧の選択・有効化・追加・複製・削除を処理する。
		/// </summary>
		bool RenderEmitters();

		/// <summary>
		/// 発生・初期化・更新モジュール・描画の設定欄を表示する。
		/// </summary>
		bool RenderStack(ParticleEmitterDefinition& emitter);

		/// <summary>
		/// プレビューの再生・停止・繰り返しと発生位置の操作欄を表示する。
		/// </summary>
		void RenderPreviewControls();

		/// <summary>
		/// ファイル操作と Undo・Redo のメニューを表示する。
		/// </summary>
		void RenderFileMenu();
	};
}
#endif
