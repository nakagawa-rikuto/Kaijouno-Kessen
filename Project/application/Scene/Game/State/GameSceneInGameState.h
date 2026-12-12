#pragma once
///===Include===///
// Base
#include "Base/GameSceneFadeState.h"
// GameUI
#include "application/Scene/Game/UI/GameSceneUI.h"
#include "application/Game/UI/Option/OptionUI.h"
// C++
#include <memory>

///=====================================================///
/// ゲームシーンフェードイン状態
///=====================================================///
class GameSceneInGameState : public GameSceneFadeState {
public:

	/// <summary>
	/// デストラクタ
	/// </summary>
	~GameSceneInGameState() override;

	/// <summary>
	/// ゲームシーンに入る際に呼び出されるオーバーライドメソッドです。
	/// </summary>
	/// <param name="gameScene">入るゲームシーンへのポインタ。</param>
	void Enter(GameScene* gameScene) override;

	/// <summary>
	/// フレームごとに呼び出される更新関数をオーバーライドします。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 描画処理を実行します。
	/// </summary>
	void Draw() override;

	/// <summary>
	/// オブジェクトを終了処理します。
	/// </summary>
	void Finalize() override;

private: ///===メンバ関数===///
	/// <summary>
	/// プレイヤーとボスの状態に応じてカメラのロックオンを更新する。
	/// </summary>
	void UpdateCameraLockOn();
	/// <summary>
	/// ビームの当たり判定を行い、命中した対象にダメージを適用する。
	/// </summary>
	void ResolveBeamShot(const Vector3& origin);

	/// ===GameSceneUI=== ///
private: ///===メンバ変数===///
	std::unique_ptr<GameSceneUI> ui_;

	/// ===OptionUI=== ///
	std::unique_ptr<OptionUI> optionUI_;
	// オプションがアクティブかどうか
	bool isOptionActive_ = false;
	float deltaTimeBeforePause_ = 0.0f;
};
