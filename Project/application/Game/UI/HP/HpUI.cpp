///===Include===///
// 対応するヘッダー
#include "HpUI.h"
// Math
#include <algorithm>
#include <cmath>

///-------------------------------------------///
/// HP ゲージの枠・背景・残量・ダメージのスプライトを解放する
///-------------------------------------------///
HpUI::~HpUI() {
	hpBackground_.reset();
	hpDamage_.reset();
	hpBar_.reset();
	hpFrame_.reset();
}

///-------------------------------------------///
/// HP ゲージの各スプライトを作り、最大 HP で表示を初期化する
///-------------------------------------------///
void HpUI::Initialize(const UILayout::Layout& layout, const char* prefix, Vector2 scale, float maxHP) {
	// レイアウトの ID 接尾辞に対応するゲージの各レイヤーを作る。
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

	// 初期状態（HP満タン）
	displayHP_ = 1.0f;
	damageHP_ = 1.0f;
	previousHP_ = 1.0f;
	maxHP_ = maxHP;
	isDamageVisible_ = false;
	damageTimer_ = 0.0f;

	UpdateSprites();
}

///-------------------------------------------///
/// 現在 HP に残量バーを近づけ、遅れてダメージバーを追従させる
///-------------------------------------------///
void HpUI::Update(float deltaTime, float currentHP) {
	// HP割合の計算
	const float ratio = (maxHP_ > 0.0f) ? std::clamp(currentHP / maxHP_, 0.0f, 1.0f) : 0.0f;

	// HP が減ったときはダメージバーを表示し、追従までの待ち時間をリセットする。
	if (ratio < previousHP_) {
		// 赤バーは現在表示されている緑バー（displayHP_）の位置で保持し、タイマーをリセット
		if (!isDamageVisible_) {
			damageHP_ = displayHP_;
		}
		damageTimer_ = 0.0f;
		isDamageVisible_ = true;
	}
	previousHP_ = ratio;

	// 残量バーの幅を現在 HP の割合に近づける。
	float easeT = easingSpeed_ * deltaTime;
	if (easeT > 1.0f) { easeT = 1.0f; }
	displayHP_ += (ratio - displayHP_) * easeT;

	// 待機時間が終わったらダメージバーを残量バーに追従させる。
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

	// スプライトへ反映
	UpdateSprites();
}

///-------------------------------------------///
/// HP 割合とダメージ割合を各バーの幅に反映する
///-------------------------------------------///
void HpUI::UpdateSprites() {
	// 赤いダメージバーと緑の残量バーの横幅をそれぞれ更新する。
	hpDamage_->SetSize({ damageSize_.x * damageHP_, damageSize_.y });
	hpDamage_->Update();
	hpBar_->SetSize({ barSize_.x * displayHP_, barSize_.y });
	hpBar_->Update();
}
