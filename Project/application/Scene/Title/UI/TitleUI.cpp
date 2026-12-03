#include "TitleUI.h"
// Service
#include "application/Game/UI/UILayout.h"
#include <Service/Sprite.h>
#include "Service/Input.h"
#include "Service/DeltaTime.h"
// Math
#include "Math/EasingMath.h"
#include <algorithm>
#include <cmath>

namespace {
	constexpr float kSlotScale[] = { 0.6f, 1.0f, 0.6f };
	constexpr int kInitialSlot[] = { 1, 2, 0 }; // Start, Option, Exit
	constexpr float kAnimationDuration = 0.3f;
}

///-------------------------------------------/// 
/// デストラクタ
///-------------------------------------------///
TitleUI::~TitleUI() {
	// スプライトのリセット
	titleSprite_.reset();
	selectSprite_.start_.reset();
	selectSprite_.option_.reset();
	selectSprite_.exit_.reset();
	selectSprite_.overlay_.reset();
	// OptionUIのリセット
	optionUI_.reset();
}

///-------------------------------------------/// 
/// 初期化処理
///-------------------------------------------///
void TitleUI::Initialize() {
	const auto layout = UILayout::Load(UILayout::Screen::Title);
	const auto scale = Service::Sprite::GetBaseScale();
	const auto createSprite = [&](const char* id, bool background = false) {
		auto sprite = std::make_unique<Object2d>();
		UILayout::InitializeSprite(*sprite, UILayout::Get(layout, id), scale, background);
		return sprite;
	};

	backgroundSprite_ = createSprite("background", true);
	titleSprite_ = createSprite("logo");
	selectSprite_.start_ = createSprite("start");
	selectSprite_.option_ = createSprite("option");
	selectSprite_.exit_ = createSprite("exit");
	selectSprite_.overlay_ = createSprite("overlay");
	customSprites_ = UILayout::CreateCustomSprites(layout, scale);

	const Object2d* items[] = {
		selectSprite_.start_.get(), selectSprite_.option_.get(), selectSprite_.exit_.get()
	};
	slotAnimation_ = {};
	for (std::size_t item = 0; item < selectionIndex_; ++item) {
		const int slot = kInitialSlot[item];
		slotIndex_[slot] = static_cast<int>(item);
		slotPositions_[slot] = items[item]->GetPosition();
		slotAnimation_.currentPosition[slot] = slotPositions_[slot];
		slotAnimation_.currentScale[slot] = kSlotScale[slot];
		itemSizes_[item] = items[item]->GetSize();
		itemColors_[item] = items[item]->GetColor();
	}

	optionUI_ = std::make_unique<OptionUI>();
	optionUI_->Initialize(OptionUI::Context::Title);
	currentSelection_ = MenuSelection::Start;
	isOptionOpen_ = false;
	isGameStart_ = false;
}

///-------------------------------------------/// 
/// 更新処理
///-------------------------------------------///
void TitleUI::Update() {
	// デルタタイムの取得
	float deltaTime = Service::DeltaTime::GetDeltaTime();

	// アニメーションの更新
	UpdateAnimation(deltaTime);

	// スプライトの位置更新
	UpdateSlotSprites();

	// 選択状態の更新
	UpdateSelecting();
}

///-------------------------------------------/// 
/// アニメーションの更新
///-------------------------------------------///
void TitleUI::UpdateAnimation(float deltaTime) {
	if (!slotAnimation_.isAnimating) {
		return;
	}

	slotAnimation_.animationTimer += deltaTime;
	const float t = (std::min)(slotAnimation_.animationTimer / kAnimationDuration, 1.0f);
	slotAnimation_.isAnimating = t < 1.0f;
	const float easedT = Easing::EaseOutCubic(t);
	for (std::size_t i = 0; i < selectionIndex_; ++i) {
		const auto& start = slotAnimation_.startPosition[i];
		const auto& target = slotPositions_[i];
		slotAnimation_.currentPosition[i] = {
			std::lerp(start.x, target.x, easedT), std::lerp(start.y, target.y, easedT)
		};
		slotAnimation_.currentScale[i] = std::lerp(kSlotScale[0], kSlotScale[i], easedT);
	}
}

///-------------------------------------------/// 
/// スプライトの位置更新
///-------------------------------------------///
void TitleUI::UpdateSlotSprites() {
	Object2d* sprites[] = {
		selectSprite_.start_.get(), selectSprite_.option_.get(), selectSprite_.exit_.get()
	};

	for (std::size_t slot = 0; slot < selectionIndex_; ++slot) {
		const int item = slotIndex_[slot];
		auto& sprite = *sprites[item];
		const float initialScale = kSlotScale[kInitialSlot[item]];
		sprite.SetPosition(slotAnimation_.currentPosition[slot]);
		sprite.SetSize(itemSizes_[item] * (slotAnimation_.currentScale[slot] / initialScale));

		const float tint = kSlotScale[slot] / initialScale;
		const auto& color = itemColors_[item];
		sprite.SetColor({
			(std::min)(color.x * tint, 1.0f), (std::min)(color.y * tint, 1.0f),
			(std::min)(color.z * tint, 1.0f), (std::min)(color.w * tint, 1.0f)
		});
	}
}

///-------------------------------------------/// 
/// 選択状態の更新
///-------------------------------------------///
void TitleUI::UpdateSelecting() {

	/// ===オプション画面の処理=== ///
	if (isOptionOpen_) {
		if (optionUI_->Update() == OptionUI::Action::Close) {
			isOptionOpen_ = false;
		}
	} else {
		/// ===メニュー選択の更新=== ///
		UpdateMenuSelection();

		/// ===決定処理=== ///
		if (Service::Input::TriggerButton(0, ControllerButtonType::A) || Service::Input::TriggerKey(DIK_SPACE)) {
			ConfirmSelection();
		}
	}
}

///-------------------------------------------/// 
/// メニュー選択の更新
///-------------------------------------------///
void TitleUI::UpdateMenuSelection() {

	// アニメーション中は入力を受け付けない
	if (slotAnimation_.isAnimating) return;

	bool moved = false;
	bool isUp = false; // 上キーが押されたかどうかのフラグ

	if (Service::Input::TriggerButton(0, ControllerButtonType::DPadUP) ||
		Service::Input::TriggerKey(DIK_W)) {
		// 上入力 → 上のアイテムが中央へ（右ローテーション）
		int tmp = slotIndex_[2];
		slotIndex_[2] = slotIndex_[1];
		slotIndex_[1] = slotIndex_[0];
		slotIndex_[0] = tmp;
		moved = true;
		isUp = true;
	}

	if (Service::Input::TriggerButton(0, ControllerButtonType::DPadDOWN) ||
		Service::Input::TriggerKey(DIK_S)) {
		// 下入力 → 下のアイテムが中央へ（左ローテーション）
		int tmp = slotIndex_[0];
		slotIndex_[0] = slotIndex_[1];
		slotIndex_[1] = slotIndex_[2];
		slotIndex_[2] = tmp;
		moved = true;
		isUp = false;
	}

	if (moved) {
		StartSlotAnimation(isUp);

		// currentSelection_ を中央スロットから同期
		static const MenuSelection selMap[selectionIndex_] = {
			MenuSelection::Start, MenuSelection::Option, MenuSelection::Exit
		};
		currentSelection_ = selMap[slotIndex_[1]];
	}
}

///-------------------------------------------/// 
/// スロットアニメーションの開始
///-------------------------------------------///
void TitleUI::StartSlotAnimation(bool isUp) {
	for (std::size_t slot = 0; slot < selectionIndex_; ++slot) {
		if (isUp && slot > 0) {
			slotAnimation_.startPosition[slot] = slotPositions_[slot - 1];
		} else if (!isUp && slot + 1 < selectionIndex_) {
			slotAnimation_.startPosition[slot] = slotPositions_[slot + 1];
		} else {
			const auto neighbor = isUp ? slot + 1 : slot - 1;
			slotAnimation_.startPosition[slot] = slotPositions_[slot] * 2.0f - slotPositions_[neighbor];
		}
	}

	slotAnimation_.animationTimer = 0.0f;
	slotAnimation_.isAnimating = true;
}

///-------------------------------------------/// 
/// メニュー決定処理
///-------------------------------------------///
void TitleUI::ConfirmSelection() {
	// Selectionに応じた処理
	switch (currentSelection_) {
	case MenuSelection::Start:
		// ゲーム開始処理へ移行
		isGameStart_ = true;
		break;
	case MenuSelection::Option:
		// オプション画面を開く
		isOptionOpen_ = true;
		optionUI_->Open();
		break;
	case MenuSelection::Exit:
		// ゲーム終了
		PostQuitMessage(0);
		break;
	}
}
