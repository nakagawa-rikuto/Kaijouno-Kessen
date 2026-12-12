///===Include===///
// 対応するヘッダー
#include "TitleUI.h"
// サービス
#include "Service/Audio.h"
// Service
#include "application/Game/UI/UILayout.h"
// サービス
#include <Service/Sprite.h>
// サービス
#include "Service/Input.h"
#include "Service/DeltaTime.h"
// Math
#include "Math/EasingMath.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>

///-------------------------------------------///
/// タイトルのスプライトとオプション画面を解放する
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
/// タイトルとメニューのレイアウト、初期選択、オプション画面を設定する
///-------------------------------------------///
void TitleUI::Initialize() {
	const auto layout = UILayout::Load(UILayout::Screen::Title);
	const auto scale = Service::Sprite::GetBaseScale();
	const auto createSprite = [&](const char* id, bool background = false) {
		auto sprite = std::make_unique<Object2d>();
		UILayout::InitializeSprite(*sprite, UILayout::Get(layout, id), scale, background);
		return sprite;
	};

	// 背景とロゴ、選択メニューと追加スプライトを作る。
	backgroundSprite_ = createSprite("background", true);
	titleSprite_ = createSprite("logo");
	selectSprite_.start_ = createSprite("start");
	selectSprite_.option_ = createSprite("option");
	selectSprite_.exit_ = createSprite("exit");
	selectSprite_.overlay_ = createSprite("overlay");
	customSprites_ = UILayout::CreateCustomSprites(layout, scale);

	// 各項目を初期スロットへ配置し、元の位置・拡大率・色を保存する。
	const Object2d* items[] = {
		selectSprite_.start_.get(), selectSprite_.option_.get(), selectSprite_.exit_.get()
	};
	slotAnimation_ = {};
	for (std::size_t item = 0; item < selectionIndex_; ++item) {
		const int slot = kInitialSlot_[item];
		slotIndex_[slot] = static_cast<int>(item);
		slotPositions_[slot] = items[item]->GetPosition();
		slotAnimation_.currentPosition[slot] = slotPositions_[slot];
		slotAnimation_.currentScale[slot] = kSlotScale_[slot];
		itemSizes_[item] = items[item]->GetSize();
		itemColors_[item] = items[item]->GetColor();
	}

	// タイトル用オプションを用意し、初期選択を「開始」に設定する。
	optionUI_ = std::make_unique<OptionUI>();
	optionUI_->Initialize(OptionUI::Context::Title);
	currentSelection_ = MenuSelection::Start;
	isOptionOpen_ = false;
	isGameStart_ = false;
	quitDelay_ = 0.0f;
}

///-------------------------------------------///
/// メニューのスクロールアニメーションと入力を処理する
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
/// メニュー移動の経過時間を進め、位置と拡大率を補間する
///-------------------------------------------///
void TitleUI::UpdateAnimation(float deltaTime) {
	if (!slotAnimation_.isAnimating) {
		return;
	}

	// 経過時間を正規化し、イージングを適用して各スロットの位置と大きさを求める。
	slotAnimation_.animationTimer += deltaTime;
	const float t = (std::min)(slotAnimation_.animationTimer / kAnimationDuration_, 1.0f);
	slotAnimation_.isAnimating = t < 1.0f;
	const float easedT = Easing::EaseOutCubic(t);
	for (std::size_t i = 0; i < selectionIndex_; ++i) {
		const auto& start = slotAnimation_.startPosition[i];
		const auto& target = slotPositions_[i];
		slotAnimation_.currentPosition[i] = {
			std::lerp(start.x, target.x, easedT), std::lerp(start.y, target.y, easedT)
		};
		slotAnimation_.currentScale[i] = std::lerp(kSlotScale_[0], kSlotScale_[i], easedT);
	}
}

///-------------------------------------------///
/// 各メニュー項目の位置・大きさ・色をスロットの状態に合わせる
///-------------------------------------------///
void TitleUI::UpdateSlotSprites() {
	Object2d* sprites[] = {
		selectSprite_.start_.get(), selectSprite_.option_.get(), selectSprite_.exit_.get()
	};

	// スロットの表示順に位置・大きさ・色を反映する。
	for (std::size_t slot = 0; slot < selectionIndex_; ++slot) {
		const int item = slotIndex_[slot];
		auto& sprite = *sprites[item];
		const float initialScale = kSlotScale_[kInitialSlot_[item]];
		sprite.SetPosition(slotAnimation_.currentPosition[slot]);
		sprite.SetSize(itemSizes_[item] * (slotAnimation_.currentScale[slot] / initialScale));

		const float tint = kSlotScale_[slot] / initialScale;
		const auto& color = itemColors_[item];
		sprite.SetColor({
			(std::min)(color.x * tint, 1.0f), (std::min)(color.y * tint, 1.0f),
			(std::min)(color.z * tint, 1.0f), (std::min)(color.w * tint, 1.0f)
		});
	}
}

///-------------------------------------------///
/// オプション画面が開いていれば操作を委ね、通常時は選択移動と決定を受け付ける
///-------------------------------------------///
void TitleUI::UpdateSelecting() {
	if (quitDelay_ > 0.0f) {
		quitDelay_ -= Service::DeltaTime::GetDeltaTime();
		if (quitDelay_ <= 0.0f) {
			PostQuitMessage(0);
		}
		return;
	}

	// オプション画面の処理
	if (isOptionOpen_) {
		if (optionUI_->Update() == OptionUI::Action::Close) {
			isOptionOpen_ = false;
		}
	} else {
		// メニュー選択の更新
		UpdateMenuSelection();

		// 決定処理
		if (Service::Input::TriggerButton(0, ControllerButtonType::A) || Service::Input::TriggerKey(DIK_SPACE)) {
			ConfirmSelection();
		}
	}
}

///-------------------------------------------///
/// 上下入力でメニューのスロットを入れ替え、中央の項目を選択する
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
		const auto nextSelection = selMap[slotIndex_[1]];
		if (nextSelection != currentSelection_) {
			Service::Audio::StartSound("UiSelect");
		}
		currentSelection_ = nextSelection;
	}
}

///-------------------------------------------///
/// スロット移動の開始位置を設定し、アニメーションを始める
///-------------------------------------------///
void TitleUI::StartSlotAnimation(bool isUp) {
	// スロット切り替えに使う開始位置と終了位置を準備する。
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
/// 中央で選択されている項目の処理を実行する
///-------------------------------------------///
void TitleUI::ConfirmSelection() {
	Service::Audio::StartSound("UiConfirm");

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
		// 決定音を鳴らしてから終了する。
		quitDelay_ = 0.2f;
		break;
	}
}
