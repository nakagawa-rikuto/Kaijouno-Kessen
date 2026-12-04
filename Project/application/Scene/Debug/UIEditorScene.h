#pragma once

#ifdef USE_IMGUI
#include "Engine/Scene/IScene.h"
#include "application/Game/UI/UILayout.h"
#include <array>
#include <optional>

class UIEditorScene : public MiiEngine::IScene {
public:
	void Initialize() override;
	void Update() override;
	void Draw() override {}

private:
	struct Document {
		UILayout::Layout layout;
		std::optional<std::size_t> selected;
		bool dirty = false;
		bool solo = false;
		bool previewController = false;
		std::string status;
	};

	void Reload(Document& document);
	void SelectSprite(Document& document, std::optional<std::size_t> index);
	void DrawProperties(Document& document);
	void DrawAddSprite(Document& document);
	void DrawRestoreSprite(Document& document);
	bool DrawTexturePicker(std::string& texture);
	void DrawPreview(Document& document);

	UILayout::Screen screen_ = UILayout::Screen::Game;
	std::array<Document, static_cast<std::size_t>(UILayout::Screen::Count)> documents_;
	std::vector<std::string> textureKeys_;
	std::string newTexture_;
	bool dragging_ = false;
};
#endif
