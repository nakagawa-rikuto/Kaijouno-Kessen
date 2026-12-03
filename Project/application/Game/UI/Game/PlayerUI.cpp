#include "PlayerUI.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// Service
#include <Service/Input.h>
// Math
#include <Math/MatrixMath.h>
#include <cmath>

///-------------------------------------------/// 
/// デストラクタ
///-------------------------------------------///
PlayerUI::~PlayerUI() {
	moveUI_.reset();
	attackUI_.reset();
	dodgeUI_.reset();
	hpUI_.reset();
}

///-------------------------------------------/// 
/// 初期化処理
///-------------------------------------------///
void PlayerUI::Initialize(Player* player, const UILayout::Layout& layout, Vector2 scale) {
	player_ = player;

	const auto createSprite = [&](const char* id) {
		auto sprite = std::make_unique<Object2d>();
		UILayout::InitializeSprite(*sprite, UILayout::Get(layout, id), scale);
		return sprite;
	};

	moveUI_ = createSprite("player.move");
	attackUI_ = createSprite("player.attack");
	dodgeUI_ = createSprite("player.dodge");

	moveUIPos_ = moveUI_->GetPosition();
	moveSize_ = moveUI_->GetSize();
	attackSize_ = attackUI_->GetSize();
	dodgeSize_ = dodgeUI_->GetSize();
	attackColor_ = attackUI_->GetColor();
	dodgeColor_ = dodgeUI_->GetColor();

	hpUI_ = std::make_unique<HpUI>();
	hpUI_->Initialize(layout, "player.hp", scale, static_cast<float>(player_->GetHP()));
}

///-------------------------------------------/// 
/// 更新処理
///-------------------------------------------///
void PlayerUI::Update() {
	/// ===フラグと色のリセット=== ///
	if (colorChange_.attackUI) {
		colorChange_.attackUI = false;
		attackUI_->SetSize(attackSize_);
		attackUI_->SetColor(attackColor_);
	} 
	if (colorChange_.dodgeActiveUI) {
		colorChange_.dodgeActiveUI = false;
		dodgeUI_->SetSize(dodgeSize_);
		dodgeUI_->SetColor(dodgeColor_);
	} 
	if (colorChange_.dodgeCooldownUI) {
		colorChange_.dodgeCooldownUI = false;
		dodgeUI_->SetSize(dodgeSize_);
		dodgeUI_->SetColor(dodgeColor_);
	}

	// スプライトの更新処理
	SpriteUpdate();

	// 色の更新処理
	ColorUpdate();

	// HPUIの更新処理
	float currentHp = static_cast<float>(player_->GetHP());
	hpUI_->Update(player_->GetDeltaTime(), currentHp);
}

///-------------------------------------------/// 
/// スプライトの更新処理
///-------------------------------------------///
void PlayerUI::SpriteUpdate() {

	/// ===入力値の取得=== ///
	Vector2 leftStickValue = player_->GetLeftStickValue();
	leftStickValue.y *= -1.0f;
	Vector2 keybordValue = player_->GetKeybordValue();
	keybordValue.y *= -1.0f;

	/// ===位置の更新=== ///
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
/// 色の更新処理
///-------------------------------------------///
void PlayerUI::ColorUpdate() {
	/// ===色変更のフラグ管理=== ///
	// 攻撃UI
	if (player_->GetActiveAttackFlag() && !colorChange_.attackUI) {
		colorChange_.attackUI = true;
		attackUI_->SetSize(attackSize_ * 1.2f);
	}
	// 回避UI
	if (player_->GetActiveDodgeFlag() && !colorChange_.dodgeActiveUI) {
		colorChange_.dodgeActiveUI = true;
		dodgeUI_->SetSize(dodgeSize_ * 1.2f);
	} else if (!player_->CanDodge() && !colorChange_.dodgeCooldownUI) {
		colorChange_.dodgeCooldownUI = true;
		dodgeUI_->SetSize(dodgeSize_ * 0.8f);
	}

	/// ===UIの色更新=== ///
	if (colorChange_.attackUI) {
		// 攻撃UI
		attackUI_->SetColor(activeColor_);
	}
	if (colorChange_.dodgeActiveUI) {
		// 回避UI
		dodgeUI_->SetColor(activeColor_);
	} 
	if (colorChange_.dodgeCooldownUI) {
		// 回避UI
		dodgeUI_->SetColor(cooldownColor_);
	}
}
