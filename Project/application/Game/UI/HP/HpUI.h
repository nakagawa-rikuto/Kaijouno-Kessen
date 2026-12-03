#pragma once
/// ===Include=== ///
#include "application/Drawing/2d/Object2d.h"
#include "application/Game/UI/UILayout.h"

///=====================================================/// 
/// HPUI
///=====================================================///
class HpUI {
public:

	HpUI() = default;
	~HpUI();

	void Initialize(const UILayout::Layout& layout, const char* prefix, Vector2 scale, float maxHp);

	/// <summary>
	/// 現在のHPと最大HPに基づいて更新します。
	/// </summary>
	/// <param name="deltaTIme">デルタタイム（秒）。</param>
	/// <param name="currentHP">現在のヒットポイント。</param>
	void Update(float deltaTime, float currentHP);

private:
	/// ===Sprite=== ///
	std::unique_ptr<Object2d> hpBackground_;	// HPバーの背景（黒）
	std::unique_ptr<Object2d> hpDamage_;		// ダメージ遅延表示（赤）
	std::unique_ptr<Object2d> hpBar_;			// 現在HP表示（緑）
	std::unique_ptr<Object2d> hpFrame_;			// HPバーの枠

	Vector2 barSize_{};
	Vector2 damageSize_{};

	/// ===HP管理=== ///
	float displayHP_ = 1.0f;					// 現在表示するHP割合（緑バー）
	float damageHP_ = 1.0f;						// ダメージ遅延表示のHP割合（赤バー）
	float previousHP_ = 1.0f;					// 前フレームのHP割合
	float maxHP_ = 100.0f;						// 最大HP

	/// ===ダメージ遅延アニメーション=== ///
	float damageTimer_ = 0.0f;					// ダメージ後の経過時間
	float damageDelay_ = 1.2f;					// 赤バーが消え始めるまでの待機時間（秒）
	float easingSpeed_ = 5.0f;					// 緑バーの減少速度（イージング）
	float redEasingSpeed_ = 15.0f;				// 赤バーの減少速度（イージング、速め）
	bool isDamageVisible_ = false;				// 赤バー表示中かどうか

private:
	/// <summary>
	/// スプライトの位置・サイズを更新します。
	/// </summary>
	void UpdateSprites();
};

