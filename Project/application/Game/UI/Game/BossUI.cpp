///===Include===///
// 対応するヘッダー
#include "BossUI.h"
// BossEnemy
#include <application/Game/Entity/Enemy/BossEnemy/BossEnemy.h>

///-------------------------------------------///
/// ボスの HP 表示オブジェクトを解放する
///-------------------------------------------///
BossUI::~BossUI() {
	hpUI_.reset();
}

///-------------------------------------------///
/// ボスとレイアウトを受け取り、現在の HP でゲージを初期化する
///-------------------------------------------///
void BossUI::Initialize(BossEnemy* boss, const UILayout::Layout& layout, Vector2 scale) {
	boss_ = boss;

	// ボス専用のレイアウトと初期 HP でゲージを作る。
	hpUI_ = std::make_unique<HpUI>();
	hpUI_->Initialize(layout, "boss.hp", scale, static_cast<float>(boss_->GetHP()));
}

///-------------------------------------------///
/// ボスの現在 HP とフレーム時間をゲージ表示に反映する
///-------------------------------------------///
void BossUI::Update() {
	// HPUIの更新
	float currentHp = static_cast<float>(boss_->GetHP());
	hpUI_->Update(boss_->GetDeltaTime(), currentHp);
}
