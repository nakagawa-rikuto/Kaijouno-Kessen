#pragma once
/// ===Include=== ///
#include "application/Drawing/2d/Object2d.h"
#include <application/Game/UI/HP/HpUI.h>

/// ===前方宣言=== ///
class Player;

///-------------------------------------------/// 
/// プレイヤーUI
///-------------------------------------------///
class PlayerUI {
public:

	PlayerUI() = default;
	~PlayerUI();

	/// <summary>
	/// プレイヤーとウィンドウサイズを使用して初期化します。
	/// </summary>
	/// <param name="player">初期化するプレイヤーへのポインター。</param>
	void Initialize(Player* player, const UILayout::Layout& layout, Vector2 scale);

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

private:
	// Player
	Player* player_;

	/// ===Object2d=== ///
	// アクション
	std::unique_ptr<Object2d> moveUI_;      // 移動UI
	std::unique_ptr<Object2d> attackUI_;    // 攻撃UI
	std::unique_ptr<Object2d> dodgeUI_;		// 回避UI
	// HPUI
	std::unique_ptr<HpUI> hpUI_;			// HPUI

	/// ===位置=== ///
	Vector2 moveUIPos_{};
	Vector2 moveSize_{};
	Vector2 attackSize_{};
	Vector2 dodgeSize_{};

	/// ===Color=== ///
	Vector4 attackColor_{};
	Vector4 dodgeColor_{};
	Vector4 activeColor_ = { 1.0f, 0.0f, 0.0f, 1.0f };   // アクティブカラー
	Vector4 cooldownColor_ = { 1.0f, 1.0f, 0.0f, 1.0f }; // クールダウンカラー

	/// ===フラグ=== ///
	struct ColorChange {
		bool attackUI = false;		  // 攻撃UIアクティブフラグ
		bool dodgeActiveUI = false;   // 回避UIアクティブフラグ
		bool dodgeCooldownUI = false; // 回避UIクールダウンフラグ
	};
	ColorChange colorChange_;

private:
	void SpriteUpdate();

	/// <summary>
	/// 色の更新処理
	/// </summary>
	void ColorUpdate();

};

