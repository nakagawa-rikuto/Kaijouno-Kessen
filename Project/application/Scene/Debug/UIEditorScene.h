#pragma once

#ifdef USE_IMGUI
///===Include===///
// エンジン
#include "Engine/Scene/IScene.h"
// ゲーム
#include "application/Game/UI/UILayout.h"
// C++ 標準ライブラリ
#include <array>
#include <optional>

class UIEditorScene : public MiiEngine::IScene {
public:
	/// <summary>
	/// テクスチャ候補と画面ごとの編集用レイアウトを読み込む。
	/// </summary>
	void Initialize() override;

	/// <summary>
	/// 画面の切り替えと JSON の保存・読み込みを処理し、編集欄とプレビューを表示する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// ImGui で表示する編集シーンの通常描画用インターフェース。
	/// </summary>
	void Draw() override {}

private: ///===メンバ変数===///
	struct Document {
		UILayout::Layout layout;
		std::optional<std::size_t> selected;
		bool dirty = false;
		bool solo = false;
		bool previewController = false;
		std::string status;
	};

private: ///===メンバ関数===///
	/// <summary>
	/// 現在の画面のレイアウトを読み直し、選択と編集状態を初期化する。
	/// </summary>
	void Reload(Document& document);

	/// <summary>
	/// 選択するスプライトと、その入力デバイスに合わせたプレビュー条件を設定する。
	/// </summary>
	void SelectSprite(Document& document, std::optional<std::size_t> index);

	/// <summary>
	/// 選択中のスプライトの見た目と配置を編集し、初期化や削除を行う。
	/// </summary>
	void DrawProperties(Document& document);

	/// <summary>
	/// テクスチャを選択し、編集中の画面に追加スプライトを作る。
	/// </summary>
	void DrawAddSprite(Document& document);

	/// <summary>
	/// 削除した既定スプライトを一覧から復元する。
	/// </summary>
	void DrawRestoreSprite(Document& document);

	/// <summary>
	/// テクスチャの候補とプレビューを表示し、選択の変更を反映する。
	/// </summary>
	bool DrawTexturePicker(std::string& texture);

	/// <summary>
	/// レイアウトを縮尺付きで描画し、選択中のスプライトのドラッグ移動を処理する。
	/// </summary>
	void DrawPreview(Document& document);

private: ///===メンバ変数===///
	UILayout::Screen screen_ = UILayout::Screen::Game;
	std::array<Document, static_cast<std::size_t>(UILayout::Screen::Count)> documents_;
	std::vector<std::string> textureKeys_;
	std::string newTexture_;
	bool dragging_ = false;
};
#endif
