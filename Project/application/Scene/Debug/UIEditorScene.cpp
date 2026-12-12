///===Include===///
// 対応するヘッダー
#include "UIEditorScene.h"

#ifdef USE_IMGUI
// エンジン
#include "Engine/System/Editor/TexturePicker.h"
// サービス
#include "Service/Locator.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>
// 外部ライブラリ・Windows SDK
#include <imgui.h>

namespace {
	///-------------------------------------------///
	/// 既定スプライトの ID を編集画面用の表示名に変換する
	///-------------------------------------------///
	const char* SpriteLabel(const char* id) {
		// 内部 ID から編集画面に表示する名前を引く。
		constexpr std::pair<std::string_view, const char*> labels[] = {
			{ "player.move", "移動アイコン" },
			{ "player.lockOn", "ロックオンアイコン" },
			{ "hud.lockOnKey", "ロックオン（Qキー）" },
			{ "hud.lockOnPad", "ロックオン（右スティック押し込み）" },
			{ "player.leftStick", "左スティック" },
			{ "player.attack", "剣アイコン" },
			{ "player.beam", "ビームアイコン" },
			{ "player.xButton", "Xボタン" },
			{ "player.dodge", "回避アイコン" },
			{ "player.aButton", "Aボタン" },
			{ "player.hp.frame", "プレイヤーHPの枠" },
			{ "player.hp.background", "プレイヤーHPの背景" },
			{ "player.hp.damage", "プレイヤーHPのダメージ表示" },
			{ "player.hp.bar", "プレイヤーHPバー" },
			{ "boss.hp.frame", "ボスHPの枠" },
			{ "boss.hp.background", "ボスHPの背景" },
			{ "boss.hp.damage", "ボスHPのダメージ表示" },
			{ "boss.hp.bar", "ボスHPバー" },
			{ "menuButton", "オプション（メニューボタン）" },
			{ "hud.playerPanel", "プレイヤーパネル" },
			{ "hud.playerPanelBottom", "プレイヤーパネル下線" },
			{ "hud.playerPanelSide", "プレイヤーパネル右線" },
			{ "hud.bossPanel", "ボスパネル" },
			{ "hud.bossPanelBottom", "ボスパネル下線" },
			{ "hud.bossPanelSide", "ボスパネル左線" },
			{ "hud.actionsPanel", "操作ガイドパネル" },
			{ "hud.actionsPanelTop", "操作ガイド上線" },
			{ "hud.actionsPanelSide", "操作ガイド左線" },
			{ "hud.playerLabel", "Player表記" },
			{ "hud.bossLabel", "Boss表記" },
			{ "hud.optionLabel", "オプション表記" },
			{ "hud.optionKey", "オプション（Esc）" },
			{ "hud.moveLabel", "移動表記" },
			{ "hud.attackLabel", "攻撃表記" },
			{ "hud.weaponLabel", "武器変更表記" },
			{ "hud.dodgeLabel", "回避表記" },
			{ "hud.cameraLabel", "カメラ表記" },
			{ "hud.cameraIcon", "カメラアイコン" },
			{ "hud.weaponPad", "武器変更（Yボタン）" },
			{ "hud.cameraPad", "カメラ（右スティック）" },
			{ "hud.moveKeyW", "移動（Wキー）" },
			{ "hud.moveKeyA", "移動（Aキー）" },
			{ "hud.moveKeyS", "移動（Sキー）" },
			{ "hud.moveKeyD", "移動（Dキー）" },
			{ "hud.attackMouse", "攻撃（左クリック）" },
			{ "hud.weaponMouse", "武器変更（ホイール）" },
			{ "hud.dodgeKey", "回避（スペースキー）" },
			{ "hud.cameraMouse", "カメラ（マウス）" },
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

	///-------------------------------------------///
	/// 基準点と回転を適用し、プレビュー上の四隅の座標を求める
	///-------------------------------------------///
	std::array<ImVec2, 4> SpriteCorners(const UILayout::Sprite& sprite, ImVec2 origin, float scale) {
		// スプライトのサイズ・基準点・回転から四隅を求める。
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

	///-------------------------------------------///
	/// 指定点が回転後のスプライトの四辺の内側にあるかを判定する
	///-------------------------------------------///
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

	///-------------------------------------------///
	/// 優先項目が選択可能なら使い、そうでなければ表示対象の先頭を探す
	///-------------------------------------------///
	std::optional<std::size_t> FindIncluded(const UILayout::Layout& layout, std::optional<std::size_t> preferred) {
		if (preferred && *preferred < layout.size() && layout[*preferred].included) {
			return preferred;
		}
		for (std::size_t i = 0; i < layout.size(); ++i) {
			if (layout[i].included) {
				return i;
			}
		}
		return std::nullopt;
	}
}

///-------------------------------------------///
/// テクスチャ候補と画面ごとの編集用レイアウトを読み込む
///-------------------------------------------///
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

///-------------------------------------------///
/// 現在の画面のレイアウトを読み直し、選択と編集状態を初期化する
///-------------------------------------------///
void UIEditorScene::Reload(Document& document) {
	UILayout::LoadStatus status;

	// 現在の画面のレイアウトを読み直して編集状態を初期化する。
	document.layout = UILayout::Load(screen_, &status);
	SelectSprite(document, FindIncluded(document.layout, document.selected));
	document.dirty = false;

	// 読み込み結果に合わせて編集画面に表示する状態を設定する。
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

///-------------------------------------------///
/// 選択するスプライトと、その入力デバイスに合わせたプレビュー条件を設定する
///-------------------------------------------///
void UIEditorScene::SelectSprite(Document& document, std::optional<std::size_t> index) {
	document.selected = index;
	dragging_ = false;
	if (index) {
		const auto display = document.layout[*index].display;
		if (display == UILayout::Display::Keyboard || display == UILayout::Display::Controller) {
			document.previewController = display == UILayout::Display::Controller;
		}
	}
}

///-------------------------------------------///
/// 画面の切り替えと JSON の保存・読み込みを処理し、編集欄とプレビューを表示する
///-------------------------------------------///
void UIEditorScene::Update() {
	// 画面種別の列挙順に対応する編集画面の名前
	static constexpr const char* kScreenLabels[] = { "ゲーム画面のHUD", "タイトル画面", "オプション（タイトル）", "オプション（ゲーム中）", "ゲームオーバー演出" };
	static_assert(std::size(kScreenLabels) == static_cast<std::size_t>(UILayout::Screen::Count));

	ImGui::SetNextWindowSize(ImVec2(1100.0f, 590.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowBgAlpha(1.0f);
	if (!ImGui::Begin("UIエディター###UIEditor")) {
		ImGui::End();
		return;
	}

	const auto index = static_cast<std::size_t>(screen_);

	// 画面を切り替え、未保存の変更がある画面を区別して表示する。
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

	// JSON の保存と再読み込みの操作を受け付ける。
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

	// 編集内容がある場合は、破棄が確認されてから読み込み直す。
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

	// プロパティ欄とプレビューを並べて表示する。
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

///-------------------------------------------///
/// 選択中のスプライトの見た目と配置を編集し、初期化や削除を行う
///-------------------------------------------///
void UIEditorScene::DrawProperties(Document& document) {
	DrawAddSprite(document);
	DrawRestoreSprite(document);
	if (!document.selected) {
		ImGui::TextDisabled("スプライトがありません。");
		return;
	}

	const auto label = [](const UILayout::Sprite& sprite) {
		return UILayout::IsCustom(sprite.id)
			? "追加 " + sprite.id.substr(UILayout::Sprite::kCustomPrefix.size()) + " / " + sprite.texture
			: SpriteLabel(sprite.id.c_str());
	};
	if (ImGui::BeginCombo("スプライト", label(document.layout[*document.selected]).c_str())) {
		for (std::size_t i = 0; i < document.layout.size(); ++i) {
			const auto& sprite = document.layout[i];
			if (!sprite.included) {
				continue;
			}
			ImGui::PushID(sprite.id.c_str());
			const bool active = i == document.selected;
			if (ImGui::Selectable(label(sprite).c_str(), active)) {
				SelectSprite(document, i);
			}
			if (active) ImGui::SetItemDefaultFocus();
			ImGui::PopID();
		}
		ImGui::EndCombo();
	}

	auto& sprite = document.layout[*document.selected];
	document.dirty |= DrawTexturePicker(sprite.texture);

	// 位置・大きさ・基準点・回転・色を編集する。
	constexpr auto clamp = ImGuiSliderFlags_AlwaysClamp;
	document.dirty |= ImGui::DragFloat2("位置", &sprite.position.x, 1.0f, -100000.0f, 100000.0f, "%.1f", clamp);
	document.dirty |= ImGui::DragFloat2("サイズ", &sprite.size.x, 1.0f, 0.01f, 100000.0f, "%.2f", clamp);
	document.dirty |= ImGui::DragFloat2("基準点", &sprite.anchor.x, 0.01f, 0.0f, 1.0f, "%.2f", clamp);
	document.dirty |= ImGui::DragFloat("回転", &sprite.rotation, 1.0f, -360.0f, 360.0f, "%.1f 度", clamp);
	document.dirty |= ImGui::ColorEdit4("色", &sprite.color.x);

	// 既定項目のリセットと、追加項目を含むスプライトの削除を処理する。
	const bool custom = UILayout::IsCustom(sprite.id);
	if (!custom && ImGui::Button("選択中のスプライトを初期値に戻す")) {
		sprite = UILayout::Get(UILayout::Defaults(screen_), sprite.id);
		document.dirty = true;
	}
	if (ImGui::Button("JSONから削除")) {
		if (custom) {
			document.layout.erase(document.layout.begin() + static_cast<std::ptrdiff_t>(*document.selected));
		} else {
			sprite.included = false;
		}
		SelectSprite(document, FindIncluded(document.layout, document.selected));
		document.dirty = true;
	}
}

///-------------------------------------------///
/// 削除した既定スプライトを一覧から復元する
///-------------------------------------------///
void UIEditorScene::DrawRestoreSprite(Document& document) {
	// 標準レイアウトに復元できる非表示項目を判定する。
	const auto canRestore = [](const UILayout::Sprite& sprite) {
		return !sprite.included && !UILayout::IsCustom(sprite.id);
	};
	if (!std::ranges::any_of(document.layout, canRestore)) {
		return;
	}

	if (ImGui::Button("削除した既定項目を復元")) {
		ImGui::OpenPopup("削除した既定項目");
	}
	if (ImGui::BeginPopup("削除した既定項目")) {
		for (std::size_t i = 0; i < document.layout.size(); ++i) {
			auto& sprite = document.layout[i];
			if (!canRestore(sprite)) {
				continue;
			}
			ImGui::PushID(sprite.id.c_str());
			if (ImGui::Selectable(SpriteLabel(sprite.id.c_str()))) {
				sprite = UILayout::Get(UILayout::Defaults(screen_), sprite.id);
				SelectSprite(document, i);
				document.dirty = true;
			}
			ImGui::PopID();
		}
		ImGui::EndPopup();
	}
}

///-------------------------------------------///
/// テクスチャを選択し、編集中の画面に追加スプライトを作る
///-------------------------------------------///
void UIEditorScene::DrawAddSprite(Document& document) {
	if (ImGui::Button("スプライトを追加")) {
		newTexture_ = "White";
		ImGui::OpenPopup("スプライトを追加");
	}
	if (!ImGui::BeginPopupModal("スプライトを追加", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
		return;
	}

	ImGui::SetNextItemWidth(260.0f);
	DrawTexturePicker(newTexture_);

	// 重複しない ID を割り当て、基準画面の中央に追加する。
	if (ImGui::Button("追加")) {
		std::string id;
		std::size_t number = 1;
		do {
			id = std::string(UILayout::Sprite::kCustomPrefix) + std::to_string(number++);
		} while (std::ranges::any_of(document.layout, [&id](const auto& sprite) { return sprite.id == id; }));

		auto& textures = *Service::Locator::GetTextureManager();
		const auto& metadata = textures.GetMetaData(newTexture_);
		const float width = static_cast<float>(metadata.width);
		const float height = static_cast<float>(metadata.height);
		const float scale = (std::min)(1.0f, 240.0f / (std::max)(width, height));
		document.layout.push_back({
			std::move(id), newTexture_, { UILayout::Sprite::kReferenceWidth * 0.5f, UILayout::Sprite::kReferenceHeight * 0.5f },
			{ width * scale, height * scale }, { 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.0f
		});
		SelectSprite(document, document.layout.size() - 1);
		document.dirty = true;
		ImGui::CloseCurrentPopup();
	}
	ImGui::SameLine();
	if (ImGui::Button("キャンセル")) {
		ImGui::CloseCurrentPopup();
	}
	ImGui::EndPopup();
}

///-------------------------------------------///
/// テクスチャの候補とプレビューを表示し、選択の変更を反映する
///-------------------------------------------///
bool UIEditorScene::DrawTexturePicker(std::string& texture) {
	// テクスチャ一覧を取得し、選択を編集中のスプライトに反映する。
	auto& textures = *Service::Locator::GetTextureManager();
	bool changed = false;
	if (ImGui::BeginCombo("テクスチャ", texture.c_str(), ImGuiComboFlags_HeightLarge)) {
		for (const auto& key : textureKeys_) {
			ImGui::PushID(key.c_str());
			if (MiiEngine::Editor::TextureChoice(textures, key, key.c_str(), texture == key)) {
				texture = key;
				changed = true;
			}
			ImGui::SetItemTooltip("%s", key.c_str());
			ImGui::PopID();
		}
		ImGui::EndCombo();
	}
	if (!MiiEngine::Editor::DrawSelectedTexture(textures, texture)) {
		ImGui::TextDisabled("テクスチャをプレビューできません");
	}
	return changed;
}

///-------------------------------------------///
/// レイアウトを縮尺付きで描画し、選択中のスプライトのドラッグ移動を処理する
///-------------------------------------------///
void UIEditorScene::DrawPreview(Document& document) {
	if (screen_ == UILayout::Screen::Game) {
		if (ImGui::RadioButton("キーボード・マウス", !document.previewController)) {
			document.previewController = false;
			dragging_ = false;
		}
		ImGui::SameLine();
		if (ImGui::RadioButton("コントローラー", document.previewController)) {
			document.previewController = true;
			dragging_ = false;
		}
	}
	ImGui::Checkbox("選択中のスプライトのみ表示", &document.solo);
	ImGui::TextDisabled("プレビュー（1920 × 1080）  選択したスプライトをドラッグして移動");

	// 基準解像度の画面が収まる縮尺と表示領域を求める。
	const auto available = ImGui::GetContentRegionAvail();
	const float scale = (std::min)(available.x / UILayout::Sprite::kReferenceWidth, available.y / UILayout::Sprite::kReferenceHeight);
	if (scale <= 0.0f) {
		return;
	}

	const auto origin = ImGui::GetCursorScreenPos();
	const ImVec2 canvasSize{ UILayout::Sprite::kReferenceWidth * scale, UILayout::Sprite::kReferenceHeight * scale };
	const ImVec2 bottomRight{ origin.x + canvasSize.x, origin.y + canvasSize.y };
	ImGui::InvisibleButton("Canvas", canvasSize);
	auto* selected = document.selected ? &document.layout[*document.selected] : nullptr;
	const bool selectedVisible = selected && UILayout::ShowsForDevice(selected->display, document.previewController);
	const auto& io = ImGui::GetIO();

	// 選択中のスプライトを押したときだけドラッグ移動を開始する。
	if (ImGui::IsItemActivated()) {
		dragging_ = selectedVisible && Contains(SpriteCorners(*selected, origin, scale), io.MousePos);
	}
	if (selectedVisible && dragging_ && ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left) &&
		(io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f)) {
		selected->position.x = std::clamp(selected->position.x + io.MouseDelta.x / scale, -100000.0f, 100000.0f);
		selected->position.y = std::clamp(selected->position.y + io.MouseDelta.y / scale, -100000.0f, 100000.0f);
		document.dirty = true;
	}

	// 現在の入力デバイスと表示条件に合わせてスプライトを描画する。
	auto* draw = ImGui::GetWindowDrawList();
	draw->AddRectFilled(origin, bottomRight, IM_COL32(42, 48, 56, 255));
	draw->PushClipRect(origin, bottomRight, true);
	auto* textures = Service::Locator::GetTextureManager();
	for (std::size_t i = 0; i < document.layout.size(); ++i) {
		const auto& sprite = document.layout[i];
		if (!sprite.included || !UILayout::ShowsForDevice(sprite.display, document.previewController) ||
			(document.solo && i != document.selected)) {
			continue;
		}
		const auto points = SpriteCorners(sprite, origin, scale);
		const auto handle = textures->GetSRVHandleGPU(sprite.texture);
		const auto color = ImGui::ColorConvertFloat4ToU32(ImVec4(sprite.color.x, sprite.color.y, sprite.color.z, sprite.color.w));
		draw->AddImageQuad(static_cast<ImTextureID>(handle.ptr), points[0], points[1], points[2], points[3],
			{ 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f }, color);
	}
	if (selectedVisible) {
		const auto corners = SpriteCorners(*selected, origin, scale);
		draw->AddPolyline(corners.data(), static_cast<int>(corners.size()), IM_COL32(94, 213, 255, 255), ImDrawFlags_Closed, 1.5f);
		const ImVec2 anchor{ origin.x + selected->position.x * scale, origin.y + selected->position.y * scale };
		draw->AddCircleFilled(anchor, 3.0f, IM_COL32(94, 213, 255, 255));
	}
	draw->PopClipRect();
}
#endif
