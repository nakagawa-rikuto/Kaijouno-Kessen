#include "GameSceneUI.h"
#include "application/Game/Entity/Player/Player.h"
#include "Math/TransformationMath.h"
// Service
#include "Service/GraphicsResourceGetter.h"

///-------------------------------------------/// 
/// 初期化処理
///-------------------------------------------///
void GameSceneUI::Initialize(Player* player, BossEnemy* boss) {
	player_ = player;
	
	/// ===ウィンドウサイズの取得=== ///
	Vector2 windowSize = {
		static_cast<float>(Service::GraphicsResourceGetter::GetWindowWidth()),
		static_cast<float>(Service::GraphicsResourceGetter::GetWindowHeight())
	};

	/// ===PlayerUI=== ///
	playerUI_ = std::make_unique<PlayerUI>();
	playerUI_->Initialize(player, windowSize);

	/// ===BossUi=== ///
	bossUI_ = std::make_unique<BossUI>();
	bossUI_->Initialize(boss, windowSize);

	/// ===OptionSprite=== ///
	optionMenuSprite_ = std::make_unique<Object2d>();
	optionMenuSprite_->Initialize("menuButton");
	optionMenuSprite_->SetPosition({ windowSize.x - 100.0f, 100.0f});
	optionMenuSprite_->SetSize({ 100.0f, 100.0f });
	optionMenuSprite_->SetAnchorPoint({ 0.5f, 0.5f });

	for (auto& mark : reticleMarks_) {
		mark.Initialize("White");
		mark.SetAnchorPoint({ 0.5f, 0.5f });
		mark.SetIsDraw(false);
	}
}

///-------------------------------------------/// 
/// 更新処理
///-------------------------------------------///
void GameSceneUI::Update() {
	/// ===UIの更新処理=== ///
	playerUI_->Update();
	bossUI_->Update();
}

void GameSceneUI::UpdateReticle(const std::optional<Vector3>& lockTarget, bool isVisible) {
	const bool showReticle = isVisible && player_->IsRangedAttackSelected();
	for (auto& mark : reticleMarks_) {
		mark.SetIsDraw(showReticle);
	}
	if (!showReticle) {
		return;
	}

	const Vector2 center = lockTarget ? Math::WorldToScreen(*lockTarget) : Vector2{
		static_cast<float>(Service::GraphicsResourceGetter::GetWindowWidth()) * 0.5f,
		static_cast<float>(Service::GraphicsResourceGetter::GetWindowHeight()) * 0.5f
	};
	const float charge = player_->GetBeamChargeRatio();
	const float radius = 24.0f - 16.0f * charge;
	const float length = 12.0f - 7.0f * charge;
	const Vector4 color = charge >= 0.99999f
		? Vector4{ 0.30f, 1.0f, 0.75f, 1.0f } : Vector4{ 1.0f, 1.0f, 1.0f, 1.0f };

	reticleMarks_[0].SetPosition({ center.x - radius, center.y });
	reticleMarks_[1].SetPosition({ center.x + radius, center.y });
	reticleMarks_[2].SetPosition({ center.x, center.y - radius });
	reticleMarks_[3].SetPosition({ center.x, center.y + radius });
	for (size_t i = 0; i < reticleMarks_.size(); ++i) {
		auto& mark = reticleMarks_[i];
		mark.SetSize(i < 2 ? Vector2{ length, 2.0f } : Vector2{ 2.0f, length });
		mark.SetColor(color);
		// カメラ更新後の座標を同じフレームのスプライト描画に反映する。
		mark.Update();
	}
}
