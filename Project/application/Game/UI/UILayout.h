#pragma once

#include "Math/Vector2.h"
#include "Math/Vector4.h"
#include <string>
#include <string_view>
#include <vector>

class Object2d;

namespace UILayout {
	enum class Screen { Game, Title, TitleOption, GameOption, GameOver, Count };
	enum class LoadStatus { Loaded, Missing, Invalid };

	inline constexpr float Width = 1920.0f;
	inline constexpr float Height = 1080.0f;

	struct Sprite {
		const char* id;
		std::string texture;
		Vector2 position;
		Vector2 size;
		Vector2 anchor;
		Vector4 color;
		float rotation;
		bool included = true;
	};

	using Layout = std::vector<Sprite>;

	const char* Name(Screen screen);
	std::string Path(Screen screen);
	Layout Defaults(Screen screen);
	Layout Load(Screen screen, LoadStatus* status = nullptr);
	const Sprite& Get(const Layout& layout, std::string_view id);
	void InitializeSprite(Object2d& object, const Sprite& sprite, Vector2 scale, bool background = false);

#ifdef USE_IMGUI
	bool Save(Screen screen, const Layout& layout);
#endif
}
