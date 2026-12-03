#include "HpUI.h"
// Math
#include <algorithm>
#include <cmath>

///-------------------------------------------/// 
/// デストラクタ
///-------------------------------------------///
HpUI::~HpUI() {
	hpBackground_.reset();
	hpDamage_.reset();
	hpBar_.reset();
	hpFrame_.reset();
}

///-------------------------------------------/// 
/// 初期化処理
///-------------------------------------------///
void HpUI::Initialize(const UILayout::Layout& layout, const char* prefix, Vector2 scale, float maxHP) {
	const auto createSprite = [&](const char* layer) {
		auto sprite = std::make_unique<Object2d>();
		UILayout::InitializeSprite(*sprite, UILayout::Get(layout, std::string(prefix) + layer), scale);
		return sprite;
	};

	hpFrame_ = createSprite(".frame");
	hpBackground_ = createSprite(".background");
	hpDamage_ = createSprite(".damage");
	hpBar_ = createSprite(".bar");
	damageSize_ = hpDamage_->GetSize();
	barSize_ = hpBar_->GetSize();

	/// ===初期状態（HP満タン）=== ///
	displayHP_ = 1.0f;
	damageHP_ = 1.0f;
	previousHP_ = 1.0f;
	maxHP_ = maxHP;
	isDamageVisible_ = false;
	damageTimer_ = 0.0f;

	UpdateSprites();
}

///-------------------------------------------/// 
/// 更新処理
///-------------------------------------------///
void HpUI::Update(float deltaTime, float currentHP) {

	/// ===HP割合の計算=== ///
	const float ratio = (maxHP_ > 0.0f) ? std::clamp(currentHP / maxHP_, 0.0f, 1.0f) : 0.0f;

	/// ===ダメージ検出=== ///
	// 前フレームよりHPが下がっていればダメージとみなす
	if (ratio < previousHP_) {
		// 赤バーは現在表示されている緑バー（displayHP_）の位置で保持し、タイマーをリセット
		if (!isDamageVisible_) {
			damageHP_ = displayHP_;
		}
		damageTimer_ = 0.0f;
		isDamageVisible_ = true;
	}
	previousHP_ = ratio;

	/// ===現在HPをイージングでスムーズに反映=== ///
	float easeT = easingSpeed_ * deltaTime;
	if (easeT > 1.0f) { easeT = 1.0f; }
	displayHP_ += (ratio - displayHP_) * easeT;

	/// ===ダメージ遅延処理=== ///
	if (isDamageVisible_) {
		damageTimer_ += deltaTime;

		if (damageTimer_ >= damageDelay_) {
			// 一定時間が経つと赤バーがイージングで速く緑バーに追いつく
			float redEaseT = redEasingSpeed_ * deltaTime;
			if (redEaseT > 1.0f) { redEaseT = 1.0f; }
			damageHP_ += (displayHP_ - damageHP_) * redEaseT;

			// 十分に近づいたら完全に合わせて非表示にする
			if (damageHP_ - displayHP_ <= 0.001f) {
				damageHP_ = displayHP_;
				isDamageVisible_ = false;
			}
		}
	} else {
		// ダメージ非表示時は赤バーも緑バーに追従させる
		damageHP_ = displayHP_;
	}

	/// ===スプライトへ反映=== ///
	UpdateSprites();
}

///-------------------------------------------/// 
/// スプライトの位置・サイズを更新する
///-------------------------------------------///
void HpUI::UpdateSprites() {
	hpDamage_->SetSize({ damageSize_.x * damageHP_, damageSize_.y });
	hpDamage_->Update();
	hpBar_->SetSize({ barSize_.x * displayHP_, barSize_.y });
	hpBar_->Update();
}
