#pragma once
/// ===Include=== ///
// Sprite
#include "application/Drawing/2d/Object2d.h"
#include "application/Game/UI/Option/OptionUI.h"
// C++
#include <memory>
#include <array>
#include <vector>

///=====================================================///
/// タイトルシーンのUIクラス
///=====================================================///
class TitleUI {
public:
	/// <summary>
	/// タイトルメニューを初期化前の状態にする。
	/// </summary>
	TitleUI() = default;

	/// <summary>
	/// タイトルのスプライトとオプション画面を解放する。
	/// </summary>
	~TitleUI();

	/// <summary>
	/// タイトルとメニューのレイアウト、初期選択、オプション画面を設定する。
	/// </summary>
	void Initialize();

	/// <summary>
	/// メニューのスクロールアニメーションと入力を処理する。
	/// </summary>
	void Update();

private: /// ===メンバ変数=== ///
	// オプションUI
	std::unique_ptr<OptionUI> optionUI_;

	/// ===スプライト=== ///
	std::unique_ptr<Object2d> titleSprite_;      // タイトル
	std::unique_ptr<Object2d> backgroundSprite_; // 背景
	std::vector<std::unique_ptr<Object2d>> customSprites_;

	/// ===セレクトスプライト=== ///
	struct SelectSprite {
		std::unique_ptr<Object2d> start_;      // 開始
		std::unique_ptr<Object2d> option_;     // オプション
		std::unique_ptr<Object2d> exit_;       // 終了
		std::unique_ptr<Object2d> overlay_;    // 選択中のオーバーレイ
	};
	SelectSprite selectSprite_;

	/// ===メニュー選択=== ///
	enum class MenuSelection {
		Start,    // 開始
		Option,   // オプション
		Exit,     // 終了
		Count	  // メニュー項目の数
	};
	static constexpr size_t selectionIndex_ = static_cast<size_t>(MenuSelection::Count); // メニュー項目数

	// スロットの拡大率、初期配置、移動時間
	static constexpr float kSlotScale_[] = { 0.6f, 1.0f, 0.6f };
	static constexpr int kInitialSlot_[] = { 1, 2, 0 }; // Start, Option, Exit
	static constexpr float kAnimationDuration_ = 0.3f;

	MenuSelection currentSelection_ = MenuSelection::Start; // 現在の選択

	/// ===フラグ=== ///
	bool isOptionOpen_ = false;      // オプション画面が開いているか
	float quitDelay_ = 0.0f;
	bool isGameStart_ = false;      // ゲーム開始フラグ

	struct SlotAnimation {
		float animationTimer = 0.0f;
		bool isAnimating = false;
		std::array<Vector2, selectionIndex_> startPosition{};
		std::array<Vector2, selectionIndex_> currentPosition{};
		std::array<float, selectionIndex_> currentScale{};
	};
	SlotAnimation slotAnimation_;
	std::array<Vector2, selectionIndex_> slotPositions_{};
	std::array<Vector2, selectionIndex_> itemSizes_{};
	std::array<Vector4, selectionIndex_> itemColors_{};
	// スロットの各スロットが表すメニュー項目のインデックス
	int slotIndex_[selectionIndex_] = { 2, 0, 1 };

public: /// ===Getter=== ///
	/// <summary>
	/// メニュー項目と選択マークのスプライトへの参照を返す。
	/// </summary>
	/// <returns>選択スプライトへの参照。</returns>
	SelectSprite& GetSelectSprite() { return selectSprite_; }

	/// <summary>
	/// ゲーム開始が選択されたかを返す。
	/// </summary>
	/// <returns>ゲームが開始されている場合は true、それ以外の場合は false。</returns>
	bool IsGameStart() const { return isGameStart_; }

private:
	/// <summary>
	/// メニュー移動の経過時間を進め、位置と拡大率を補間する。
	/// </summary>
	/// <param name="deltaTime">デルタタイム</param>
	void UpdateAnimation(float deltaTime);

	/// <summary>
	/// 各メニュー項目の位置・大きさ・色をスロットの状態に合わせる。
	/// </summary>
	void UpdateSlotSprites();

	/// <summary>
	/// オプション画面が開いていれば操作を委ね、通常時は選択移動と決定を受け付ける。
	/// </summary>
	void UpdateSelecting();

	/// <summary>
	/// 上下入力でメニューのスロットを入れ替え、中央の項目を選択する。
	/// </summary>
	void UpdateMenuSelection();

	/// <summary>
	/// スロット移動の開始位置を設定し、アニメーションを始める。
	/// </summary>
	void StartSlotAnimation(bool flag);

	/// <summary>
	/// 中央で選択されている項目の処理を実行する。
	/// </summary>
	void ConfirmSelection();
};
