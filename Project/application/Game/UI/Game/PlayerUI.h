#pragma once
///===Include===///
// ゲーム
#include "application/Drawing/2d/Object2d.h"
// ゲーム
#include <application/Game/UI/HP/HpUI.h>

/// ===前方宣言=== ///
class Player;

///-------------------------------------------///
/// プレイヤーUI
///-------------------------------------------///
class PlayerUI {
public:
	/// <summary>
	/// プレイヤーの HUD を初期化前の状態にする。
	/// </summary>
	PlayerUI() = default;

	/// <summary>
	/// プレイヤーの HP ゲージと操作アイコンを解放する。
	/// </summary>
	~PlayerUI();

	/// <summary>
	/// レイアウトから HP ゲージと移動・回避・攻撃の表示を初期化する。
	/// </summary>
	/// <param name="player">初期化するプレイヤーへのポインター。</param>
	void Initialize(Player* player, const UILayout::Layout& layout, Vector2 scale);

	/// <summary>
	/// 現在の入力と攻撃状態を読み取り、プレイヤーの HUD を更新する。
	/// </summary>
	void Update(bool beamFired);

private: ///===メンバ変数===///
	// Player
	Player* player_;

	/// ===Object2d=== ///
	// アクション
	std::unique_ptr<Object2d> moveUI_;      // 移動UI
	struct AttackIcon {
		std::unique_ptr<Object2d> sprite;
		Vector2 position{};
		Vector2 size{};
		Vector4 color{};
	};
	AttackIcon swordIcon_;
	AttackIcon beamIcon_;
	float slotProgress_ = 0.0f;
	float beamFlashRemaining_ = 0.0f;
	std::unique_ptr<Object2d> dodgeUI_;		// 回避UI
	// HPUI
	std::unique_ptr<HpUI> hpUI_;			// HPUI

	/// ===位置=== ///
	Vector2 moveUIPos_{};
	Vector2 moveSize_{};
	Vector2 dodgeSize_{};

	/// ===Color=== ///
	Vector4 dodgeColor_{};
	Vector4 activeColor_ = { 1.0f, 0.0f, 0.0f, 1.0f };   // アクティブカラー
	Vector4 cooldownColor_ = { 1.0f, 1.0f, 0.0f, 1.0f }; // クールダウンカラー

private: ///===メンバ関数===///
	/// <summary>
	/// 入力デバイスと移動入力に合わせて移動ガイドの位置と大きさを更新する。
	/// </summary>
	void SpriteUpdate();

	/// <summary>
	/// 回避中かどうかに応じて回避ガイドの色を更新する。
	/// </summary>
	void UpdateDodgeUI();

	/// <summary>
	/// 攻撃種別の切り替えと、チャージ・発射に応じた攻撃アイコンの表示を更新する。
	/// </summary>
	void UpdateAttackUI(bool beamFired, float deltaTime);
};
