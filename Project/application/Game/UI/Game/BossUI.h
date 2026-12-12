#pragma once
///===Include===///
// ゲーム
#include <application/Drawing/2d/Object2d.h>
#include <application/Game/UI/HP/HpUI.h>

/// ===前方宣言=== ///
class BossEnemy;

///=====================================================///
/// ボスUI
///=====================================================///
class BossUI {
public:
	/// <summary>
	/// ボスの HP 表示を初期化前の状態にする。
	/// </summary>
	BossUI() = default;

	/// <summary>
	/// ボスの HP 表示オブジェクトを解放する。
	/// </summary>
	~BossUI();

	/// <summary>
	/// ボスとレイアウトを受け取り、現在の HP でゲージを初期化する。
	/// </summary>
	/// <param name="boss">初期化するボスエネミーへのポインタ。</param>
	void Initialize(BossEnemy* boss, const UILayout::Layout& layout, Vector2 scale);

	/// <summary>
	/// ボスの現在 HP とフレーム時間をゲージ表示に反映する。
	/// </summary>
	void Update();

private: ///===メンバ変数===///
	// ボスエネミーへのポインタ
	BossEnemy* boss_;

	/// ===Object2D=== ///
	// HPUI
	std::unique_ptr<HpUI> hpUI_;
};
