#include "UIEditorScene.h"

#ifdef USE_IMGUI
#include "Engine/System/Editor/TexturePicker.h"
#include "Service/Locator.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>
#include <imgui.h>

namespace {
	constexpr const char* kScreenLabels[] = { "ゲーム画面のHUD", "タイトル画面", "オプション（タイトル）", "オプション（ゲーム中）", "ゲームオーバー演出" };
	static_assert(std::size(kScreenLabels) == static_cast<std::size_t>(UILayout::Screen::Count));

	const char* SpriteLabel(const char* id) {
		constexpr std::pair<std::string_view, const char*> labels[] = {
			{ "player.move", "移動アイコン" },
			{ "player.leftStick", "左スティック" },
			{ "player.attack", "攻撃アイコン" },
			{ "player.xButton", "Xボタン" },
			{ "player.dodge", "回避アイコン" },
			{ "player.aButton", "Aボタン" },
			{ "player.attackDirection", "攻撃方向" },
			{ "player.hp.frame", "プレイヤーHPの枠" },
			{ "player.hp.background", "プレイヤーHPの背景" },
			{ "player.hp.damage", "プレイヤーHPのダメージ表示" },
			{ "player.hp.bar", "プレイヤーHPバー" },
			{ "boss.hp.frame", "ボスHPの枠" },
			{ "boss.hp.background", "ボスHPの背景" },
			{ "boss.hp.damage", "ボスHPのダメージ表示" },
			{ "boss.hp.bar", "ボスHPバー" },
			{ "menuButton", "メニューボタン" },
			{ "reticle.left", "照準（左）" },
			{ "reticle.right", "照準（右）" },
			{ "reticle.top", "照準（上）" },
			{ "reticle.bottom", "照準（下）" },
			{ "background", "背景" },
			{ "logo", "タイトルロゴ" },
			{ "start", "開始" },
			{ "option", "オプション" },
			{ "exit", "終了" },
			{ "overlay", "選択マーク" },
			{ "dim", "暗幕" },
			{ "volumeLabel", "音量ラベル" },
			{ "volumeTrack", "音量バーの背景" },
			{ "volumeFill", "音量バー" },
			{ "closeLabel", "閉じるラベル" },
			{ "titleLabel", "タイトルに戻るラベル" },
			{ "result", "ゲームオーバー画像" },
			{ "blackout", "暗転用の画像" },
		};
		const auto entry = std::find_if(std::begin(labels), std::end(labels), [id](const auto& label) {
			return label.first == id;
		});
		return entry != std::end(labels) ? entry->second : id;
	}

	std::array<ImVec2, 4> SpriteCorners(const UILayout::Sprite& sprite, ImVec2 origin, float scale) {
		const float angle = sprite.rotation * (std::numbers::pi_v<float> / 180.0f);
		const float cosAngle = std::cos(angle);
		const float sinAngle = std::sin(angle);
		const float left = -sprite.anchor.x * sprite.size.x;
		const float top = -sprite.anchor.y * sprite.size.y;
		const float right = left + sprite.size.x;
		const float bottom = top + sprite.size.y;
		const auto point = [&](float x, float y) {
			return ImVec2{
				origin.x + (sprite.position.x + x * cosAngle - y * sinAngle) * scale,
				origin.y + (sprite.position.y + x * sinAngle + y * cosAngle) * scale
			};
		};
		return { point(left, top), point(right, top), point(right, bottom), point(left, bottom) };
	}

	bool Contains(const std::array<ImVec2, 4>& corners, ImVec2 point) {
		for (std::size_t i = 0; i < corners.size(); ++i) {
			const auto& a = corners[i];
			const auto& b = corners[(i + 1) % corners.size()];
			if ((b.x - a.x) * (point.y - a.y) - (b.y - a.y) * (point.x - a.x) < 0.0f) {
				return false;
			}
		}
		return true;
	}
}

void UIEditorScene::Initialize() {
	IScene::Initialize();
	textureKeys_ = Service::Locator::GetTextureManager()->GetSpriteTextureKeys();
	for (std::size_t i = 0; i < documents_.size(); ++i) {
		screen_ = static_cast<UILayout::Screen>(i);
		documents_[i].solo = screen_ == UILayout::Screen::GameOver;
		Reload(documents_[i]);
	}
	screen_ = UILayout::Screen::Game;
}

void UIEditorScene::Reload(Document& document) {
	UILayout::LoadStatus status;
	document.layout = UILayout::Load(screen_, &status);
	document.dirty = false;
	dragging_ = false;
	switch (status) {
	case UILayout::LoadStatus::Loaded:
		document.status = "読み込みました";
		break;
	case UILayout::LoadStatus::Missing:
		document.status = "JSONが見つからないため、既定値を表示しています。";
		break;
	case UILayout::LoadStatus::Invalid:
		document.status = "JSONを読み込めないため、既定値を表示しています。";
		break;
	}
}

void UIEditorScene::Update() {
	ImGui::SetNextWindowSize(ImVec2(1100.0f, 590.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowBgAlpha(1.0f);
	if (!ImGui::Begin("UIエディター###UIEditor")) {
		ImGui::End();
		return;
	}

	const auto index = static_cast<std::size_t>(screen_);
	if (ImGui::BeginCombo("画面", kScreenLabels[index])) {
		for (std::size_t i = 0; i < documents_.size(); ++i) {
			std::string label = kScreenLabels[i];
			if (documents_[i].dirty) {
				label += " *";
			}
			if (ImGui::Selectable(label.c_str(), i == index)) {
				screen_ = static_cast<UILayout::Screen>(i);
				dragging_ = false;
			}
		}
		ImGui::EndCombo();
	}

	auto& document = documents_[static_cast<std::size_t>(screen_)];
	if (ImGui::Button("JSONに保存")) {
		if (UILayout::Save(screen_, document.layout)) {
			document.dirty = false;
			document.status = "保存しました。シーンに入り直すと反映されます。";
		} else {
			document.status = "保存に失敗しました。設定値と保存先を確認してください。";
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("JSONを読み込む")) {
		if (document.dirty) {
			ImGui::OpenPopup("未保存の変更を破棄しますか？");
		} else {
			Reload(document);
		}
	}
	if (ImGui::BeginPopupModal("未保存の変更を破棄しますか？", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
		ImGui::TextUnformatted("この画面の未保存の変更を破棄して、JSONから読み込み直します。");
		if (ImGui::Button("破棄して読み込む")) {
			Reload(document);
			ImGui::CloseCurrentPopup();
		}
		ImGui::SameLine();
		if (ImGui::Button("キャンセル")) {
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}

	ImGui::TextUnformatted(UILayout::Path(screen_).c_str());
	const char* status = document.dirty ? "未保存の変更あり" : "未保存の変更なし";
	ImGui::Text("%s | %s", status, document.status.c_str());

	const float panelWidth = (std::min)(340.0f, ImGui::GetContentRegionAvail().x * 0.45f);
	if (ImGui::BeginChild("Properties", ImVec2(panelWidth, 0.0f), ImGuiChildFlags_Borders)) {
		DrawProperties(document);
	}
	ImGui::EndChild();
	ImGui::SameLine();
	if (ImGui::BeginChild("Preview", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders)) {
		DrawPreview(document);
	}
	ImGui::EndChild();
	ImGui::End();
}

void UIEditorScene::DrawProperties(Document& document) {
	const auto label = [](const UILayout::Sprite& sprite) {
		std::string text = SpriteLabel(sprite.id);
		if (!sprite.included) {
			text += "（削除）";
		}
		return text;
	};
	if (ImGui::BeginCombo("スプライト", label(document.layout[document.selected]).c_str())) {
		for (std::size_t i = 0; i < document.layout.size(); ++i) {
			const auto& sprite = document.layout[i];
			ImGui::PushID(sprite.id);
			const bool active = i == document.selected;
			if (ImGui::Selectable(label(sprite).c_str(), active)) {
				document.selected = i;
				dragging_ = false;
			}
			if (active) ImGui::SetItemDefaultFocus();
			ImGui::PopID();
		}
		ImGui::EndCombo();
	}

	auto& sprite = document.layout[document.selected];
	if (!sprite.included) {
		ImGui::TextWrapped("この項目はJSONに保存されません。");
		if (ImGui::Button("既定値で復元")) {
			sprite = UILayout::Defaults(screen_)[document.selected];
			document.dirty = true;
		}
		return;
	}

	auto& textures = *Service::Locator::GetTextureManager();
	if (ImGui::BeginCombo("テクスチャ", sprite.texture.c_str(), ImGuiComboFlags_HeightLarge)) {
		for (const auto& key : textureKeys_) {
			ImGui::PushID(key.c_str());
			if (MiiEngine::Editor::TextureChoice(textures, key, key.c_str(), sprite.texture == key)) {
				sprite.texture = key;
				document.dirty = true;
			}
			ImGui::SetItemTooltip("%s", key.c_str());
			ImGui::PopID();
		}
		ImGui::EndCombo();
	}
	if (!MiiEngine::Editor::DrawSelectedTexture(textures, sprite.texture)) {
		ImGui::TextDisabled("テクスチャをプレビューできません");
	}

	constexpr auto clamp = ImGuiSliderFlags_AlwaysClamp;
	document.dirty |= ImGui::DragFloat2("位置", &sprite.position.x, 1.0f, -100000.0f, 100000.0f, "%.1f", clamp);
	document.dirty |= ImGui::DragFloat2("サイズ", &sprite.size.x, 1.0f, 0.01f, 100000.0f, "%.2f", clamp);
	document.dirty |= ImGui::DragFloat2("基準点", &sprite.anchor.x, 0.01f, 0.0f, 1.0f, "%.2f", clamp);
	document.dirty |= ImGui::DragFloat("回転", &sprite.rotation, 1.0f, -360.0f, 360.0f, "%.1f 度", clamp);
	document.dirty |= ImGui::ColorEdit4("色", &sprite.color.x);

	if (ImGui::Button("選択中のスプライトを初期値に戻す")) {
		sprite = UILayout::Defaults(screen_)[document.selected];
		document.dirty = true;
	}
	if (ImGui::Button("JSONから削除")) {
		sprite.included = false;
		document.dirty = true;
		dragging_ = false;
	}
}

void UIEditorScene::DrawPreview(Document& document) {
	ImGui::Checkbox("選択中のスプライトのみ表示", &document.solo);
	ImGui::TextDisabled("プレビュー（1920 × 1080）  選択したスプライトをドラッグして移動");
	const auto available = ImGui::GetContentRegionAvail();
	const float scale = (std::min)(available.x / UILayout::Width, available.y / UILayout::Height);
	if (scale <= 0.0f) {
		return;
	}

	const auto origin = ImGui::GetCursorScreenPos();
	const ImVec2 canvasSize{ UILayout::Width * scale, UILayout::Height * scale };
	const ImVec2 bottomRight{ origin.x + canvasSize.x, origin.y + canvasSize.y };
	ImGui::InvisibleButton("Canvas", canvasSize);
	auto& selected = document.layout[document.selected];
	const auto& io = ImGui::GetIO();
	if (ImGui::IsItemActivated()) {
		dragging_ = selected.included && Contains(SpriteCorners(selected, origin, scale), io.MousePos);
	}
	if (dragging_ && ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left) &&
		(io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f)) {
		selected.position.x = std::clamp(selected.position.x + io.MouseDelta.x / scale, -100000.0f, 100000.0f);
		selected.position.y = std::clamp(selected.position.y + io.MouseDelta.y / scale, -100000.0f, 100000.0f);
		document.dirty = true;
	}

	auto* draw = ImGui::GetWindowDrawList();
	draw->AddRectFilled(origin, bottomRight, IM_COL32(42, 48, 56, 255));
	draw->PushClipRect(origin, bottomRight, true);
	auto* textures = Service::Locator::GetTextureManager();
	for (std::size_t i = 0; i < document.layout.size(); ++i) {
		const auto& sprite = document.layout[i];
		if (!sprite.included || (document.solo && i != document.selected)) {
			continue;
		}
		const auto points = SpriteCorners(sprite, origin, scale);
		const auto handle = textures->GetSRVHandleGPU(sprite.texture);
		const auto color = ImGui::ColorConvertFloat4ToU32(ImVec4(sprite.color.x, sprite.color.y, sprite.color.z, sprite.color.w));
		draw->AddImageQuad(static_cast<ImTextureID>(handle.ptr), points[0], points[1], points[2], points[3],
			{ 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f }, color);
	}
	if (selected.included) {
		const auto corners = SpriteCorners(selected, origin, scale);
		draw->AddPolyline(corners.data(), static_cast<int>(corners.size()), IM_COL32(94, 213, 255, 255), ImDrawFlags_Closed, 1.5f);
		const ImVec2 anchor{ origin.x + selected.position.x * scale, origin.y + selected.position.y * scale };
		draw->AddCircleFilled(anchor, 3.0f, IM_COL32(94, 213, 255, 255));
	}
	draw->PopClipRect();
}
#endif
