#include "BossUI.h"
// BossEnemy
#include <application/Game/Entity/Enemy/BossEnemy/BossEnemy.h>

///-------------------------------------------/// 
/// デストラクタ
///-------------------------------------------///
BossUI::~BossUI() {
	hpUI_.reset();
}

///-------------------------------------------/// 
/// 初期化処理
///-------------------------------------------///
void BossUI::Initialize(BossEnemy* boss, const UILayout::Layout& layout, Vector2 scale) {
	boss_ = boss;
	hpUI_ = std::make_unique<HpUI>();
	hpUI_->Initialize(layout, "boss.hp", scale, static_cast<float>(boss_->GetHP()));
}

///-------------------------------------------/// 
/// 更新処理
///-------------------------------------------///
void BossUI::Update() {
	// HPUIの更新
	float currentHp = static_cast<float>(boss_->GetHP());
	hpUI_->Update(boss_->GetDeltaTime(), currentHp);
}
