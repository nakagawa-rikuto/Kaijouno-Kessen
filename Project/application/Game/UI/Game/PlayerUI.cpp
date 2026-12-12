///===Include===///
// 対応するヘッダー
#include "PlayerUI.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// Service
#include <Service/Input.h>
// Math
#include <Math/MatrixMath.h>
// 数学
#include "Math/EasingMath.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>
#include <numbers>

///-------------------------------------------///
/// プレイヤーの HP ゲージと操作アイコンを解放する
///-------------------------------------------///
PlayerUI::~PlayerUI() {
	moveUI_.reset();
	dodgeUI_.reset();
	hpUI_.reset();
}

///-------------------------------------------///
/// レイアウトから HP ゲージと移動・回避・攻撃の表示を初期化する
///-------------------------------------------///
void PlayerUI::Initialize(Player* player, const UILayout::Layout& layout, Vector2 scale) {
	// プレイヤーを参照し、レイアウトから各アイコンを登録する。
	player_ = player;

	const auto createSprite = [&](const char* id) {
		auto sprite = std::make_unique<Object2d>();
		UILayout::InitializeSprite(*sprite, UILayout::Get(layout, id), scale);
		return sprite;
	};

	moveUI_ = createSprite("player.move");
	for (auto* icon : { &swordIcon_, &beamIcon_ }) {
		icon->sprite = createSprite(icon == &swordIcon_ ? "player.attack" : "player.beam");
		icon->position = icon->sprite->GetPosition();
		icon->size = icon->sprite->GetSize();
		icon->color = icon->sprite->GetColor();
	}
	slotProgress_ = player_->IsRangedAttackSelected() ? 1.0f : 0.0f;
	beamFlashRemaining_ = 0.0f;
	UpdateAttackUI(false, 0.0f);
	dodgeUI_ = createSprite("player.dodge");

	moveUIPos_ = moveUI_->GetPosition();
	moveSize_ = moveUI_->GetSize();
	dodgeSize_ = dodgeUI_->GetSize();
	dodgeColor_ = dodgeUI_->GetColor();

	hpUI_ = std::make_unique<HpUI>();
	hpUI_->Initialize(layout, "player.hp", scale, static_cast<float>(player_->GetHP()));
}

///-------------------------------------------///
/// 現在の入力と攻撃状態を読み取り、プレイヤーの HUD を更新する
///-------------------------------------------///
void PlayerUI::Update(bool beamFired) {
	const float deltaTime = player_->GetDeltaTime();
	SpriteUpdate();
	UpdateDodgeUI();
	UpdateAttackUI(beamFired, deltaTime);
	hpUI_->Update(deltaTime, static_cast<float>(player_->GetHP()));
}

///-------------------------------------------///
/// 入力デバイスと移動入力に合わせて移動ガイドの位置と大きさを更新する
///-------------------------------------------///
void PlayerUI::SpriteUpdate() {
	// 入力値の取得
	Vector2 leftStickValue = player_->GetLeftStickValue();
	leftStickValue.y *= -1.0f;
	Vector2 keybordValue = player_->GetKeybordValue();
	keybordValue.y *= -1.0f;

	// 位置の更新
	DeviceType activeDevice = Service::Input::GetActiveDevice();
	bool isValue = false;
	Vector2 moveValue = { 0.0f, 0.0f };

	// デバイスの判定
	if (activeDevice == DeviceType::Controller) {
		isValue = std::abs(leftStickValue.x) > 0.1f || std::abs(leftStickValue.y) > 0.1f;
		moveValue = leftStickValue;
	} else {
		isValue = std::abs(keybordValue.x) > 0.1f || std::abs(keybordValue.y) > 0.1f;
		moveValue = keybordValue;
	}

	// 移動UIの位置更新
	moveUI_->SetPosition(moveUIPos_ + moveValue * 5.0f);

	// 移動UIのサイズ更新
	if (isValue) {
		moveUI_->SetSize(moveSize_ * 1.2f);
	} else {
		moveUI_->SetSize(moveSize_);
	}
}

///-------------------------------------------///
/// 回避中かどうかに応じて回避ガイドの色を更新する
///-------------------------------------------///
void PlayerUI::UpdateDodgeUI() {
	// 回避の状態に合わせてアイコンの表示を更新する。
	if (player_->GetActiveDodgeFlag()) {
		dodgeUI_->SetSize(dodgeSize_ * 1.2f);
		dodgeUI_->SetColor(activeColor_);
	} else if (!player_->CanDodge()) {
		dodgeUI_->SetSize(dodgeSize_ * 0.8f);
		dodgeUI_->SetColor(cooldownColor_);
	} else {
		dodgeUI_->SetSize(dodgeSize_);
		dodgeUI_->SetColor(dodgeColor_);
	}
}

///-------------------------------------------///
/// 攻撃種別の切り替えと、チャージ・発射に応じた攻撃アイコンの表示を更新する
///-------------------------------------------///
void PlayerUI::UpdateAttackUI(bool beamFired, float deltaTime) {
	constexpr float switchDuration = 0.28f;
	constexpr float shotFlashDuration = 0.22f;
	constexpr float standbySize = 0.55f;
	constexpr float standbyOpacity = 0.48f;

	// 切り替えの途中で再入力された場合は、現在の位置から逆向きに動かす。
	const float direction = player_->IsRangedAttackSelected() ? 1.0f : -1.0f;
	slotProgress_ = std::clamp(slotProgress_ + direction * deltaTime / switchDuration, 0.0f, 1.0f);
	const float progress = Easing::EaseInOutSine(slotProgress_);
	const float arc = 0.32f * std::sin(progress * std::numbers::pi_v<float>);
	const Vector2 offset{
		(beamIcon_.position.y - swordIcon_.position.y) * arc,
		(swordIcon_.position.x - beamIcon_.position.x) * arc
	};

	// 発射時の点滅を開始または減衰させ、近接攻撃とチャージの状態を取得する。
	beamFlashRemaining_ = beamFired ? shotFlashDuration : (std::max)(0.0f, beamFlashRemaining_ - deltaTime);
	const bool meleeActive = player_->IsMeleeAttacking();
	const bool beamCharging = player_->IsChargingBeam();
	const bool beamFlashing = beamFlashRemaining_ > 0.0f;

	// アイコンの位置を補間し、選択中か攻撃中かで大きさと透明度を調節する。
	const auto setIcon = [&](AttackIcon& icon, const Vector2& other, float travel, float side, float emphasis,
		const Vector4& color, bool attacking) {
		icon.sprite->SetPosition({
			std::lerp(icon.position.x, other.x, travel) + offset.x * side,
			std::lerp(icon.position.y, other.y, travel) + offset.y * side
		});
		const float scale = std::lerp(standbySize, 1.0f, emphasis);
		icon.sprite->SetSize(icon.size * (attacking ? scale * 1.2f : scale));
		icon.sprite->SetColor({
			color.x, color.y, color.z, icon.color.w * std::lerp(standbyOpacity, 1.0f, emphasis)
		});
	};

	// 攻撃中、チャージ中、発射直後の状態に対応する色を反映する。
	const auto& swordColor = meleeActive ? activeColor_ : swordIcon_.color;
	const auto& beamColor = beamFlashing ? activeColor_ : beamCharging ? cooldownColor_ : beamIcon_.color;
	setIcon(swordIcon_, beamIcon_.position, progress, 1.0f, 1.0f - progress, swordColor, meleeActive);
	setIcon(beamIcon_, swordIcon_.position, progress, -1.0f, progress, beamColor, beamFlashing);
}
