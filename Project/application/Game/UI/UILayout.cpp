#include "UILayout.h"

#include "application/Drawing/2d/Object2d.h"
#include "Engine/System/Managers/TextureManager.h"
#include "Service/Locator.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <json.hpp>

namespace UILayout {
namespace {
	using Json = nlohmann::json;
	constexpr int kLayoutVersion = 2;

	Layout OptionDefaults() {
		return {
			{ "dim", "White", { 0.0f, 0.0f }, { 1920.0f, 1080.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.7f }, 0.0f },
			{ "volumeLabel", "OptionVolume", { 960.0f, 360.0f }, { 180.0f, 60.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "volumeTrack", "White", { 608.0f, 407.0f }, { 704.0f, 44.0f }, { 0.0f, 0.0f }, { 0.28f, 0.28f, 0.28f, 1.0f }, 0.0f },
			{ "volumeFill", "White", { 616.0f, 415.0f }, { 688.0f, 28.0f }, { 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "closeLabel", "OptionClose", { 960.0f, 540.0f }, { 180.0f, 60.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
		};
	}

	template <std::size_t Count>
	std::array<float, Count> ReadVector(const Json& value) {
		if (!value.is_array() || value.size() != Count) {
			throw std::invalid_argument("Invalid UI layout vector");
		}
		std::array<float, Count> result{};
		for (std::size_t i = 0; i < Count; ++i) {
			if (!value[i].is_number()) {
				throw std::invalid_argument("Invalid UI layout component");
			}
			result[i] = value[i].get<float>();
		}
		return result;
	}

	bool IsValid(const Sprite& sprite) {
		const auto inRange = [](float value, float min, float max) {
			return std::isfinite(value) && value >= min && value <= max;
		};
		return !sprite.texture.empty() &&
			Service::Locator::GetTextureManager()->IsSpriteTexture(sprite.texture) &&
			inRange(sprite.position.x, -100000.0f, 100000.0f) &&
			inRange(sprite.position.y, -100000.0f, 100000.0f) &&
			inRange(sprite.size.x, 0.01f, 100000.0f) && inRange(sprite.size.y, 0.01f, 100000.0f) &&
			inRange(sprite.anchor.x, 0.0f, 1.0f) && inRange(sprite.anchor.y, 0.0f, 1.0f) &&
			inRange(sprite.color.x, 0.0f, 1.0f) && inRange(sprite.color.y, 0.0f, 1.0f) &&
			inRange(sprite.color.z, 0.0f, 1.0f) && inRange(sprite.color.w, 0.0f, 1.0f) &&
			inRange(sprite.rotation, -360.0f, 360.0f);
	}
}

const char* Name(Screen screen) {
	switch (screen) {
	case Screen::Game: return "Game";
	case Screen::Title: return "Title";
	case Screen::TitleOption: return "TitleOption";
	case Screen::GameOption: return "GameOption";
	case Screen::GameOver: return "GameOver";
	case Screen::Count: break;
	}
	assert(false);
	return "";
}

std::string Path(Screen screen) {
	return std::string("Resource/Json/UI/") + Name(screen) + ".json";
}

Layout Defaults(Screen screen) {
	switch (screen) {
	case Screen::Game:
		return {
			{ "player.move", "MoveUI", { 60.0f, 915.0f }, { 60.0f, 60.0f }, { 0.5f, 0.5f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0.0f },
			{ "player.leftStick", "leftStick", { 60.0f, 975.0f }, { 30.0f, 30.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "player.attack", "AttackUI", { 150.0f, 915.0f }, { 60.0f, 60.0f }, { 0.5f, 0.5f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0.0f },
			{ "player.xButton", "xButton", { 150.0f, 975.0f }, { 30.0f, 30.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "player.dodge", "DodgeUI", { 240.0f, 915.0f }, { 60.0f, 60.0f }, { 0.5f, 0.5f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0.0f },
			{ "player.aButton", "aButton", { 240.0f, 975.0f }, { 30.0f, 30.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "player.attackDirection", "AttackDirection", { 960.0f, 540.0f }, { 90.0f, 90.0f }, { 0.5f, 0.5f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0.0f },
			{ "player.hp.frame", "White", { 10.0f, 1005.0f }, { 300.0f, 30.0f }, { 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "player.hp.background", "White", { 10.0f, 1005.0f }, { 300.0f, 30.0f }, { 0.0f, 0.0f }, { 0.1f, 0.1f, 0.1f, 1.0f }, 0.0f },
			{ "player.hp.damage", "White", { 10.0f, 1005.0f }, { 300.0f, 30.0f }, { 0.0f, 0.0f }, { 0.9f, 0.15f, 0.15f, 1.0f }, 0.0f },
			{ "player.hp.bar", "White", { 10.0f, 1005.0f }, { 300.0f, 30.0f }, { 0.0f, 0.0f }, { 0.1f, 0.85f, 0.2f, 1.0f }, 0.0f },
			{ "boss.hp.frame", "White", { 60.0f, 95.0f }, { 500.0f, 40.0f }, { 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "boss.hp.background", "White", { 60.0f, 95.0f }, { 500.0f, 40.0f }, { 0.0f, 0.0f }, { 0.1f, 0.1f, 0.1f, 1.0f }, 0.0f },
			{ "boss.hp.damage", "White", { 60.0f, 95.0f }, { 500.0f, 40.0f }, { 0.0f, 0.0f }, { 0.9f, 0.15f, 0.15f, 1.0f }, 0.0f },
			{ "boss.hp.bar", "White", { 60.0f, 95.0f }, { 500.0f, 40.0f }, { 0.0f, 0.0f }, { 0.1f, 0.85f, 0.2f, 1.0f }, 0.0f },
			{ "menuButton", "menuButton", { 1820.0f, 100.0f }, { 100.0f, 100.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "reticle.left", "White", { 936.0f, 540.0f }, { 12.0f, 2.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "reticle.right", "White", { 984.0f, 540.0f }, { 12.0f, 2.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "reticle.top", "White", { 960.0f, 516.0f }, { 2.0f, 12.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "reticle.bottom", "White", { 960.0f, 564.0f }, { 2.0f, 12.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
		};

	case Screen::Title:
		return {
			{ "background", "White", { 0.0f, 0.0f }, { 2000.0f, 2000.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0.0f },
			{ "logo", "Title", { 960.0f, 270.0f }, { 1000.0f, 1000.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "start", "Start", { 960.0f, 675.0f }, { 200.0f, 50.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "option", "Option", { 960.0f, 765.0f }, { 120.0f, 30.0f }, { 0.5f, 0.5f }, { 0.6f, 0.6f, 0.6f, 0.6f }, 0.0f },
			{ "exit", "Exit", { 960.0f, 585.0f }, { 120.0f, 30.0f }, { 0.5f, 0.5f }, { 0.6f, 0.6f, 0.6f, 0.6f }, 0.0f },
			{ "overlay", "OverLay", { 960.0f, 675.0f }, { 400.0f, 80.0f }, { 0.5f, 0.5f }, { 0.8f, 0.8f, 0.8f, 0.8f }, 0.0f },
		};

	case Screen::TitleOption:
		return OptionDefaults();

	case Screen::GameOption:
	{
		auto layout = OptionDefaults();
		layout.push_back({ "titleLabel", "OptionTitle", { 960.0f, 650.0f }, { 312.0f, 60.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f });
		return layout;
	}

	case Screen::GameOver:
		return {
			{ "result", "GameOverAnimation", { 960.0f, 540.0f }, { 2020.0f, 1180.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f },
			{ "blackout", "White", { 960.0f, 540.0f }, { 1920.0f, 1080.0f }, { 0.5f, 0.5f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0.0f },
		};
	case Screen::Count:
		break;
	}
	assert(false);
	return {};
}

Layout Load(Screen screen, LoadStatus* status) {
	auto defaults = Defaults(screen);
	const auto path = Path(screen);
	std::error_code error;
	const bool exists = std::filesystem::exists(path, error);
	if (status) {
		*status = !exists && !error ? LoadStatus::Missing : LoadStatus::Invalid;
	}
	if (!exists || error) {
		return defaults;
	}

	std::ifstream input(path);
	if (!input) {
		return defaults;
	}

	try {
		const Json document = Json::parse(input);
		const auto& version = document.at("version");
		const auto& sprites = document.at("sprites");
		if (!version.is_number_integer() || (version != 1 && version != kLayoutVersion) || !sprites.is_object()) {
			return defaults;
		}

		auto layout = defaults;
		const bool missingUsesDefaults = version == 1;
		for (auto& sprite : layout) {
			const auto item = sprites.find(sprite.id);
			if (item == sprites.end()) {
				sprite.included = missingUsesDefaults;
				continue;
			}

			const auto position = ReadVector<2>(item->at("position"));
			const auto size = ReadVector<2>(item->at("size"));
			const auto anchor = ReadVector<2>(item->at("anchor"));
			const auto color = ReadVector<4>(item->at("color"));
			const auto& rotation = item->at("rotation");
			if (!rotation.is_number()) {
				return defaults;
			}
			sprite.texture = item->at("texture").get<std::string>();
			sprite.position = { position[0], position[1] };
			sprite.size = { size[0], size[1] };
			sprite.anchor = { anchor[0], anchor[1] };
			sprite.color = { color[0], color[1], color[2], color[3] };
			sprite.rotation = rotation.get<float>();
			if (!IsValid(sprite)) {
				return defaults;
			}
		}
		if (status) {
			*status = LoadStatus::Loaded;
		}
		return layout;
	} catch (const Json::exception&) {
		return defaults;
	} catch (const std::invalid_argument&) {
		return defaults;
	}
}

const Sprite& Get(const Layout& layout, std::string_view id) {
	const auto item = std::find_if(layout.begin(), layout.end(), [id](const Sprite& sprite) {
		return sprite.id == id;
	});
	assert(item != layout.end());
	return *item;
}

void InitializeSprite(Object2d& object, const Sprite& sprite, Vector2 scale, bool background) {
	// 削除した項目はレイアウトの基準値だけ残し、描画には登録しない。
	if (sprite.included) {
		object.Initialize(sprite.texture, background ? MiiEngine::GroundType::Back : MiiEngine::GroundType::Front);
	}
	object.SetPosition({ sprite.position.x * scale.x, sprite.position.y * scale.y });
	object.SetSize({ sprite.size.x * scale.x, sprite.size.y * scale.y });
	object.SetAnchorPoint(sprite.anchor);
	object.SetColor(sprite.color);
	object.SetRotation(sprite.rotation * (3.14159265358979323846f / 180.0f));
	object.SetIsDraw(sprite.included);
	object.Update();
}

#ifdef USE_IMGUI
bool Save(Screen screen, const Layout& layout) {
	Json sprites = Json::object();
	for (const auto& sprite : layout) {
		if (!sprite.included) {
			continue;
		}
		if (!IsValid(sprite)) {
			return false;
		}
		sprites[sprite.id] = {
			{ "texture", sprite.texture },
			{ "position", { sprite.position.x, sprite.position.y } },
			{ "size", { sprite.size.x, sprite.size.y } },
			{ "anchor", { sprite.anchor.x, sprite.anchor.y } },
			{ "color", { sprite.color.x, sprite.color.y, sprite.color.z, sprite.color.w } },
			{ "rotation", sprite.rotation }
		};
	}

	const Json document = { { "version", kLayoutVersion }, { "sprites", std::move(sprites) } };
	const std::filesystem::path path = Path(screen);
	std::error_code error;
	std::filesystem::create_directories(path.parent_path(), error);
	if (error) {
		return false;
	}

	auto temporary = path;
	temporary += "." + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".tmp";
	std::ofstream output(temporary, std::ios::binary);
	output << document.dump(2) << '\n';
	output.close();
	if (output) {
		std::filesystem::rename(temporary, path, error);
		if (!error) {
			return true;
		}
	}

	std::filesystem::remove(temporary, error);
	return false;
}
#endif
}
