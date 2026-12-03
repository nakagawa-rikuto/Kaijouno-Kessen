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
	TitleUI() = default;
	~TitleUI();

	/// <summary>
	/// 初期化処理
	/// </summary>
	void Initialize();

	/// <summary>
	/// 更新処理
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
	MenuSelection currentSelection_ = MenuSelection::Start; // 現在の選択

	/// ===フラグ=== ///
	bool isOptionOpen_ = false;      // オプション画面が開いているか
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
	/// 選択スプライトを取得します。
	/// </summary>
	/// <returns>選択スプライトへの参照。</returns>
	SelectSprite& GetSelectSprite() { return selectSprite_; }

	/// <summary>
	/// ゲームが開始されているかどうかを取得します。
	/// </summary>
	/// <returns>ゲームが開始されている場合は true、それ以外の場合は false。</returns>
	bool IsGameStart() const { return isGameStart_; }

private:

	/// <summary>
	/// アニーメーションを更新
	/// </summary>
	/// <param name="deltaTime">デルタタイム</param>
	void UpdateAnimation(float deltaTime);

	/// <summary>
	/// スプライトの位置更新
	/// </summary>
	void UpdateSlotSprites();

	/// <summary>
	/// 選択状態を更新します。
	/// </summary>
	void UpdateSelecting();

	/// <summary>
	/// メニューの選択状態の更新処理
	/// </summary>
	void UpdateMenuSelection();

	/// <summary>
	/// アニメーションの開始
	/// </summary>
	void StartSlotAnimation(bool flag);

	/// <summary>
	/// メニューの選択決定処理
	/// </summary>
	void ConfirmSelection();

};

