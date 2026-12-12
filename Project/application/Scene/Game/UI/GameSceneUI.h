#pragma once
///===Include===///
// ゲーム
#include "application/Game/UI/Game/PlayerUI.h"
#include "application/Game/UI/Game/BossUI.h"
// 数学
#include "Math/Vector3.h"
// C++ 標準ライブラリ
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
	/// <summary>
	/// ゲーム画面の HUD を初期化前の状態にする。
	/// </summary>
	GameSceneUI() = default;

	/// <summary>
	/// プレイヤーとボスの UI、照準、追加スプライトを破棄する。
	/// </summary>
	~GameSceneUI() = default;

	/// <summary>
	/// レイアウトから操作ガイド、HP ゲージ、照準の基準位置とサイズを初期化する。
	/// </summary>
	/// <param name="player">初期化するプレイヤーへのポインタ。</param>
	/// <param name="boss">初期化するボスエネミーへのポインタ。</param>
	void Initialize(Player* player, BossEnemy* boss);

	/// <summary>
	/// プレイヤーとボスの HUD に現在の状態を反映する。
	/// </summary>
	void Update(bool beamFired = false);

	/// <summary>
	/// 入力デバイスに応じて表示する操作ガイドを切り替える。
	/// </summary>
	void UpdateInputGuides();

	/// <summary>
	/// ロックオンアイコンと遠距離攻撃の照準に現在の状態を反映する。
	/// </summary>
	void UpdateAim(const std::optional<Vector3>& lockTarget, bool isVisible);

private: ///===メンバ変数===///
	Player* player_ = nullptr;
	Object2d lockOnIcon_;
	Vector4 lockOnBaseColor_{};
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
