///===Include===///
// 対応するヘッダー
#include "TexturePicker.h"
// C++ 標準ライブラリ
#include <algorithm>

#ifdef USE_IMGUI

namespace MiiEngine::Editor {

	///-------------------------------------------///
	/// 市松模様の背景に、縦横比を保ったテクスチャのサムネイルを描画する。
	///-------------------------------------------///
	bool DrawTextureThumbnail(TextureManager& textures, const std::string& key, ImVec2 origin, float side) {
		// テクスチャが描画に使えるハンドルと寸法を持つか確認する。
		const auto handle = textures.GetSRVHandleGPU(key);
		if (handle.ptr == 0) return false;

		const auto& metadata = textures.GetMetaData(key);
		if (metadata.width == 0 || metadata.height == 0) return false;

		// テクスチャの透過部分が見えるよう、背景に市松模様を描く。
		auto* draw = ImGui::GetWindowDrawList();
		const ImVec2 end{ origin.x + side, origin.y + side };
		draw->AddRectFilled(origin, end, IM_COL32(53, 53, 53, 255));
		constexpr int cells = 6;
		const float cell = side / cells;
		for (int y = 0; y < cells; ++y) {
			for (int x = y % 2; x < cells; x += 2) {
				const ImVec2 corner{ origin.x + static_cast<float>(x) * cell,
					origin.y + static_cast<float>(y) * cell };
				draw->AddRectFilled(corner, { corner.x + cell, corner.y + cell }, IM_COL32(89, 89, 89, 255));
			}
		}

		// 縦横比を保ったまま正方形の領域に収め、中央に配置する。
		const float width = static_cast<float>(metadata.width);
		const float height = static_cast<float>(metadata.height);
		const float scale = side / (std::max)(width, height);
		const ImVec2 imageSize{ width * scale, height * scale };
		const ImVec2 topLeft{ origin.x + (side - imageSize.x) * 0.5f,
			origin.y + (side - imageSize.y) * 0.5f };
		draw->AddImage(static_cast<ImTextureID>(handle.ptr), topLeft,
			{ topLeft.x + imageSize.x, topLeft.y + imageSize.y });
		return true;
	}

	///-------------------------------------------///
	/// サムネイル付きのテクスチャ候補を表示し、クリックされたかを返す。
	///-------------------------------------------///
	bool TextureChoice(TextureManager& textures, const std::string& key, const char* label, bool selected) {
		constexpr float thumbnail = 34.0f;

		// 選択行を確保し、選択済みの項目へ初期フォーカスを合わせる。
		const bool clicked = ImGui::Selectable("##Texture", selected, 0, { 0.0f, thumbnail + 4.0f });
		if (selected) ImGui::SetItemDefaultFocus();

		// 見えている行だけにサムネイルと名前を描画する。
		if (ImGui::IsItemVisible()) {
			const auto row = ImGui::GetItemRectMin();
			const ImVec2 image{ row.x + 3.0f, row.y + 2.0f };
			DrawTextureThumbnail(textures, key, image, thumbnail);
			ImGui::GetWindowDrawList()->AddText(
				{ image.x + thumbnail + 7.0f, image.y + (thumbnail - ImGui::GetTextLineHeight()) * 0.5f },
				ImGui::GetColorU32(ImGuiCol_Text), label);
		}
		return clicked;
	}

	///-------------------------------------------///
	/// 選択中のテクスチャをプレビューし、描画できた場合は表示領域を確保する。
	///-------------------------------------------///
	bool DrawSelectedTexture(TextureManager& textures, const std::string& key) {
		constexpr float previewSide = 112.0f;
		if (!DrawTextureThumbnail(textures, key, ImGui::GetCursorScreenPos(), previewSide)) {
			return false;
		}

		// プレビューの表示領域を確保し、後続の項目の位置を進める。
		ImGui::Dummy({ previewSide, previewSide });
		return true;
	}

}

#endif
