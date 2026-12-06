#pragma once
/// ===Include=== ///
#include "application/Game/UI/Game/PlayerUI.h"
#include "application/Game/UI/Game/BossUI.h"
#include "Math/Vector3.h"
#include <array>
#include <optional>
#include <vector>

/// ===前方宣言=== ///
class Player;
class BossEnemy;

///=====================================================/// 
/// GameSceneUI
///=====================================================///
class GameSceneUI {
public:

	GameSceneUI() = default;
	~GameSceneUI() = default;

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="player">初期化するプレイヤーへのポインタ。</param>
	/// <param name="boss">初期化するボスエネミーへのポインタ。</param>
	void Initialize(Player* player, BossEnemy* boss);

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update(bool beamFired = false);
	void UpdateInputGuides();
	void UpdateReticle(const std::optional<Vector3>& lockTarget, bool isVisible);

private:
	Player* player_ = nullptr;
	std::array<Object2d, 4> reticleMarks_;
	std::array<Vector2, 4> reticleOffsets_{};
	std::array<Vector2, 4> reticleSizes_{};
	std::array<Vector4, 4> reticleColors_{};

	/// ===Class=== ///
	// PlayerUI
	std::unique_ptr<PlayerUI> playerUI_;
	// BossUI
	std::unique_ptr<BossUI> bossUI_;

	struct HudSprite {
		std::unique_ptr<Object2d> sprite;
		UILayout::Display display;
	};
	std::vector<HudSprite> hudSprites_;
	std::vector<std::unique_ptr<Object2d>> customSprites_;
};

