#include "GameSceneUI.h"
#include "application/Game/Entity/Player/Player.h"
#include "Math/TransformationMath.h"
// Service
#include "Service/GraphicsResourceGetter.h"
#include "Service/Input.h"
#include "Service/Sprite.h"

///-------------------------------------------/// 
/// 初期化処理
///-------------------------------------------///
void GameSceneUI::Initialize(Player* player, BossEnemy* boss) {
	player_ = player;
	const auto layout = UILayout::Load(UILayout::Screen::Game);
	const auto scale = Service::Sprite::GetBaseScale();
	const Vector2 center{ UILayout::Width * 0.5f * scale.x, UILayout::Height * 0.5f * scale.y };

	hudSprites_.clear();
	for (const auto& setting : layout) {
		if (!setting.included || setting.display == UILayout::Display::Scene) {
			continue;
		}
		auto sprite = std::make_unique<Object2d>();
		UILayout::InitializeSprite(*sprite, setting, scale);
		hudSprites_.push_back({ std::move(sprite), setting.display });
	}
	UpdateInputGuides();

	playerUI_ = std::make_unique<PlayerUI>();
	playerUI_->Initialize(player, layout, scale);
	bossUI_ = std::make_unique<BossUI>();
	bossUI_->Initialize(boss, layout, scale);

	const char* ids[] = { "reticle.left", "reticle.right", "reticle.top", "reticle.bottom" };
	for (size_t i = 0; i < reticleMarks_.size(); ++i) {
		auto& mark = reticleMarks_[i];
		UILayout::InitializeSprite(mark, UILayout::Get(layout, ids[i]), scale);
		reticleOffsets_[i] = mark.GetPosition();
		reticleOffsets_[i] -= center;
		reticleSizes_[i] = mark.GetSize();
		reticleColors_[i] = mark.GetColor();
		mark.SetIsDraw(false);
	}

	customSprites_ = UILayout::CreateCustomSprites(layout, scale);
}

///-------------------------------------------/// 
/// 更新処理
///-------------------------------------------///
void GameSceneUI::Update(bool beamFired) {
	/// ===UIの更新処理=== ///
	playerUI_->Update(beamFired);
	bossUI_->Update();
}

void GameSceneUI::UpdateInputGuides() {
	const bool controller = Service::Input::GetActiveDevice() == DeviceType::Controller;
	for (const auto& hud : hudSprites_) {
		hud.sprite->SetIsDraw(UILayout::ShowsForDevice(hud.display, controller));
	}
}

void GameSceneUI::UpdateReticle(const std::optional<Vector3>& lockTarget, bool isVisible) {
	const bool showReticle = isVisible && player_->IsRangedAttackSelected();
	for (auto& mark : reticleMarks_) {
		mark.SetIsDraw(showReticle);
	}
	if (!showReticle) {
		return;
	}

	Vector2 center = lockTarget ? Math::WorldToScreen(*lockTarget) : Vector2{
		static_cast<float>(Service::GraphicsResourceGetter::GetWindowWidth()) * 0.5f,
		static_cast<float>(Service::GraphicsResourceGetter::GetWindowHeight()) * 0.5f
	};
	const float charge = player_->GetBeamChargeRatio();
	const float radiusScale = 1.0f - (16.0f / 24.0f) * charge;
	const float lengthScale = 1.0f - (7.0f / 12.0f) * charge;

	for (size_t i = 0; i < reticleMarks_.size(); ++i) {
		auto& mark = reticleMarks_[i];
		mark.SetPosition(center + reticleOffsets_[i] * radiusScale);
		const auto& size = reticleSizes_[i];
		mark.SetSize(i < 2 ? Vector2{ size.x * lengthScale, size.y } : Vector2{ size.x, size.y * lengthScale });
		const auto& color = reticleColors_[i];
		mark.SetColor(charge >= 0.99999f ? Vector4{ 0.30f, 1.0f, 0.75f, color.w } : color);
		// カメラ更新後の座標を同じフレームのスプライト描画に反映する。
		mark.Update();
	}
}
