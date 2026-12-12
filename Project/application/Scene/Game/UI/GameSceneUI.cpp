///===Include===///
// 対応するヘッダー
#include "GameSceneUI.h"
// ゲーム
#include "application/Game/Entity/Player/Player.h"
// 数学
#include "Math/TransformationMath.h"
// Service
#include "Service/GraphicsResourceGetter.h"
#include "Service/Input.h"
#include "Service/Sprite.h"

///-------------------------------------------///
/// レイアウトから操作ガイド、HP ゲージ、照準の基準位置とサイズを初期化する
///-------------------------------------------///
void GameSceneUI::Initialize(Player* player, BossEnemy* boss) {
	player_ = player;
	const auto layout = UILayout::Load(UILayout::Screen::Game);
	const auto scale = Service::Sprite::GetBaseScale();
	const Vector2 center{ UILayout::Sprite::kReferenceWidth * 0.5f * scale.x, UILayout::Sprite::kReferenceHeight * 0.5f * scale.y };

	// HUD と入力ガイドのスプライトを作り、入力デバイスに応じた表示を設定する。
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

	// プレイヤーとボスの状態を表示する UI を初期化する。
	playerUI_ = std::make_unique<PlayerUI>();
	playerUI_->Initialize(player, layout, scale);
	UILayout::InitializeSprite(lockOnIcon_, UILayout::Get(layout, "player.lockOn"), scale);
	lockOnBaseColor_ = lockOnIcon_.GetColor();
	bossUI_ = std::make_unique<BossUI>();
	bossUI_->Initialize(boss, layout, scale);

	// 照準の 4 本のマークについて、中央からの距離と元の大きさ・色を記録する。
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
/// プレイヤーとボスの HUD に現在の状態を反映する
///-------------------------------------------///
void GameSceneUI::Update(bool beamFired) {
	/// ===UIの更新処理=== ///
	playerUI_->Update(beamFired);
	bossUI_->Update();
}

///-------------------------------------------///
/// 入力デバイスに応じて表示する操作ガイドを切り替える
///-------------------------------------------///
void GameSceneUI::UpdateInputGuides() {
	const bool controller = Service::Input::GetActiveDevice() == DeviceType::Controller;
	for (const auto& hud : hudSprites_) {
		hud.sprite->SetIsDraw(UILayout::ShowsForDevice(hud.display, controller));
	}
}

///-------------------------------------------///
/// ロックオンアイコンと遠距離攻撃の照準に現在の状態を反映する
///-------------------------------------------///
void GameSceneUI::UpdateAim(const std::optional<Vector3>& lockTarget, bool isVisible) {
	const Vector4 lockedColor{ 1.0f, 0.0f, 0.0f, lockOnBaseColor_.w };
	lockOnIcon_.SetColor(lockTarget ? lockedColor : lockOnBaseColor_);
	lockOnIcon_.Update();

	// 遠距離攻撃が選択されている場合に照準を表示する。
	const bool showReticle = isVisible && player_->IsRangedAttackSelected();
	for (auto& mark : reticleMarks_) {
		mark.SetIsDraw(showReticle);
	}
	if (!showReticle) {
		return;
	}

	// ロックオン対象を画面に投影し、対象がいない場合は画面中央を基準にする。
	Vector2 center = lockTarget ? Math::WorldToScreen(*lockTarget) : Vector2{
		static_cast<float>(Service::GraphicsResourceGetter::GetWindowWidth()) * 0.5f,
		static_cast<float>(Service::GraphicsResourceGetter::GetWindowHeight()) * 0.5f
	};

	// チャージ進行率に応じて照準マークの間隔と長さを縮める。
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
