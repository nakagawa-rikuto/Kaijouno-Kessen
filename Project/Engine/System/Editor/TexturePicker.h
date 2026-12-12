#pragma once
///===Include===///
#ifdef USE_IMGUI
// エンジン
#include "Engine/System/Managers/TextureManager.h"
// 外部ライブラリ・Windows SDK
#include <imgui.h>

namespace MiiEngine::Editor {
	/// <summary>
	/// 市松模様の背景に、縦横比を保ったテクスチャのサムネイルを描画する。
	/// </summary>
	bool DrawTextureThumbnail(TextureManager& textures, const std::string& key, ImVec2 origin, float side);

	/// <summary>
	/// サムネイル付きのテクスチャ候補を表示し、クリックされたかを返す。
	/// </summary>
	bool TextureChoice(TextureManager& textures, const std::string& key, const char* label, bool selected);

	/// <summary>
	/// 選択中のテクスチャをプレビューし、描画できた場合は表示領域を確保する。
	/// </summary>
	bool DrawSelectedTexture(TextureManager& textures, const std::string& key);
}
#endif
