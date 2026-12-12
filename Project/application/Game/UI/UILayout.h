#pragma once

///===Include===///
// 数学
#include "Math/Vector2.h"
#include "Math/Vector4.h"
// C++ 標準ライブラリ
#include <memory>
#include <string>
#include <string_view>
#include <vector>

class Object2d;

namespace UILayout {
	enum class Screen { Game, Title, TitleOption, GameOption, GameOver, Count };
	enum class LoadStatus { Loaded, Missing, Invalid };
	enum class Display { Scene, Hud, Keyboard, Controller };

	struct Sprite {
		// スプライトの配置基準となる画面サイズと追加項目の ID 接頭辞
		static constexpr float kReferenceWidth = 1920.0f;
		static constexpr float kReferenceHeight = 1080.0f;
		static constexpr std::string_view kCustomPrefix = "custom.";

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

	/// <summary>
	/// 設定された表示条件が現在の入力デバイスに合うかを判定する。
	/// </summary>
	constexpr bool ShowsForDevice(Display display, bool controller) {
		return display != (controller ? Display::Keyboard : Display::Controller);
	}

	using Layout = std::vector<Sprite>;

	// エディターで追加した項目の ID かどうかを判定する。
	bool IsCustom(std::string_view id);

	/// <summary>
	/// 画面の種類に対応する保存用の名前を返す。
	/// </summary>
	const char* Name(Screen screen);

	/// <summary>
	/// 画面の種類に対応するレイアウト JSON のパスを返す。
	/// </summary>
	std::string Path(Screen screen);

	/// <summary>
	/// 指定画面の既定スプライト一覧と表示条件を組み立てる。
	/// </summary>
	Layout Defaults(Screen screen);

	/// <summary>
	/// 画面のレイアウトを読み込み、旧版の項目を補い、失敗時は既定値を返す。
	/// </summary>
	Layout Load(Screen screen, LoadStatus* status = nullptr);

	/// <summary>
	/// 指定 ID に対応するスプライトの設定を取得する。
	/// </summary>
	const Sprite& Get(const Layout& layout, std::string_view id);

	/// <summary>
	/// スプライトを描画に登録し、画面倍率を掛けて位置とサイズなどを設定する。
	/// </summary>
	void InitializeSprite(Object2d& object, const Sprite& sprite, Vector2 scale, bool background = false);

	/// <summary>
	/// レイアウトに含まれる追加スプライトを生成する。
	/// </summary>
	std::vector<std::unique_ptr<Object2d>> CreateCustomSprites(const Layout& layout, Vector2 scale);

#ifdef USE_IMGUI
	/// <summary>
	/// 表示対象のスプライトを検証し、一時ファイルを経由して JSON に保存する。
	/// </summary>
	bool Save(Screen screen, const Layout& layout);
#endif
}
