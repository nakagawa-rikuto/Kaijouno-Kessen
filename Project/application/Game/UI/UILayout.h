#pragma once

#include "Math/Vector2.h"
#include "Math/Vector4.h"
#include <memory>
#include <string>
#include <string_view>
#include <vector>

class Object2d;

namespace UILayout {
	enum class Screen { Game, Title, TitleOption, GameOption, GameOver, Count };
	enum class LoadStatus { Loaded, Missing, Invalid };
	enum class Display { Scene, Hud, Keyboard, Controller };

	inline constexpr std::string_view CustomPrefix = "custom.";
	inline constexpr float Width = 1920.0f;
	inline constexpr float Height = 1080.0f;

	struct Sprite {
		std::string id;
		std::string texture;
		Vector2 position;
		Vector2 size;
		Vector2 anchor;
		Vector4 color;
		float rotation;
		bool included = true;
		Display display = Display::Scene;
	};

	constexpr bool ShowsForDevice(Display display, bool controller) {
		return display != (controller ? Display::Keyboard : Display::Controller);
	}

	using Layout = std::vector<Sprite>;

	bool IsCustom(std::string_view id);
	const char* Name(Screen screen);
	std::string Path(Screen screen);
	Layout Defaults(Screen screen);
	Layout Load(Screen screen, LoadStatus* status = nullptr);
	const Sprite& Get(const Layout& layout, std::string_view id);
	void InitializeSprite(Object2d& object, const Sprite& sprite, Vector2 scale, bool background = false);
	std::vector<std::unique_ptr<Object2d>> CreateCustomSprites(const Layout& layout, Vector2 scale);

#ifdef USE_IMGUI
	bool Save(Screen screen, const Layout& layout);
#endif
}
