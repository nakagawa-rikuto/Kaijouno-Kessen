#include "PlayerUI.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// Service
#include <Service/Input.h>
// Math
#include <Math/MatrixMath.h>
#include <Math/Matrix4x4.h>
#include <Math/TransformationMath.h>
#include <cmath>

///-------------------------------------------/// 
/// デストラクタ
///-------------------------------------------///
PlayerUI::~PlayerUI() {
	moveUI_.reset();
	attackUI_.reset();
	dodgeUI_.reset();
	xButton_.reset();
	aButton_.reset();
	leftStick_.reset();
	attackDirectionUI_.reset();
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
	leftStick_ = createSprite("player.leftStick");
	attackUI_ = createSprite("player.attack");
	xButton_ = createSprite("player.xButton");
	dodgeUI_ = createSprite("player.dodge");
	aButton_ = createSprite("player.aButton");
	attackDirectionUI_ = createSprite("player.attackDirection");

	moveUIPos_ = moveUI_->GetPosition();
	moveSize_ = moveUI_->GetSize();
	attackSize_ = attackUI_->GetSize();
	dodgeSize_ = dodgeUI_->GetSize();
	attackColor_ = attackUI_->GetColor();
	dodgeColor_ = dodgeUI_->GetColor();
	attackDirectionOffset_ = attackDirectionUI_->GetPosition();
	attackDirectionOffset_ -= { UILayout::Width * 0.5f * scale.x, UILayout::Height * 0.5f * scale.y };
	attackDirectionRotation_ = attackDirectionUI_->GetRotation();
	attackDirectionMinDistance_ = Length(attackDirectionUI_->GetSize());

	hpUI_ = std::make_unique<HpUI>();
	hpUI_->Initialize(layout, "player.hp", scale, static_cast<float>(player_->GetHP()));
	ChangeDevice();
}

///-------------------------------------------/// 
/// 更新処理
///-------------------------------------------///
void PlayerUI::Update() {
	/// ===デバイスに応じての処理=== ///
	if (Service::Input::IsDeviceChanged()) {
		ChangeDevice();
	}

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

	// 攻撃方向UIの更新処理
	AttackDirectionUpdate();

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

///-------------------------------------------/// 
/// 攻撃方向UIの更新処理
///-------------------------------------------///
void PlayerUI::AttackDirectionUpdate() {
	// 早期リターン
	if (Service::Input::GetActiveDevice() != DeviceType::Keyboard) return;

	/// ===マウスカーソル位置(スクリーン座標)の取得=== ///
	POINT mousePosition = Service::Input::GetMousePosition();
	Vector2 mouseScreenPos = {
		static_cast<float>(mousePosition.x),
		static_cast<float>(mousePosition.y)
	};

	/// ===Playerのスクリーン座標の取得=== ///
	Vector2 playerScreenPos = Math::WorldToScreen(player_->GetTransform().translate);

	/// ===Playerからマウス位置への方向・距離を計算=== ///
	Vector2 direction = mouseScreenPos - playerScreenPos;
	float distance = std::sqrt(direction.x * direction.x + direction.y * direction.y);

	/// ===UIの表示位置を決定=== ///
	Vector2 uiPosition = mouseScreenPos;

	if (distance < attackDirectionMinDistance_) {
		Vector2 normalizedDirection;
		if (distance > 0.0001f) {
			// 現在の方向を正規化
			normalizedDirection = { direction.x / distance, direction.y / distance };
		}
		// Playerから最小距離分だけ離した位置にクランプ
		uiPosition = playerScreenPos + normalizedDirection * attackDirectionMinDistance_;
		// 向きの計算にも正規化済みの方向を反映
		direction = normalizedDirection;
	}

	// 攻撃方向UIの位置を更新
	attackDirectionUI_->SetPosition(uiPosition + attackDirectionOffset_);

	/// ===向きの計算=== ///
	if (direction.x != 0.0f || direction.y != 0.0f) {
		float rotation = std::atan2(direction.x, -direction.y);
		attackDirectionUI_->SetRotation(rotation + attackDirectionRotation_);
	}
}

///-------------------------------------------/// 
/// デバイス変更時の処理
///-------------------------------------------///
void PlayerUI::ChangeDevice() {
	// キーボードの場合
	if (Service::Input::GetActiveDevice() == DeviceType::Keyboard) {
		// 攻撃方向UIの描画を有効化
		attackDirectionUI_->SetIsDraw(false);

	// コントローラーの場合
	} else {
		// 攻撃方向UIの描画を無効化
		attackDirectionUI_->SetIsDraw(false);
	}
}
