#pragma once
///===Include===///
// Base
#include "Base/GameSceneFadeState.h"
// GameClearAnimation
#include "application/Game/Animation/GameClearAnimation.h"

///=====================================================///
/// ゲームクリア演出状態
///=====================================================///
class GameSceneGameClearState : public GameSceneFadeState {
public:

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

private: ///===メンバ変数===///
	GameClearAnimation gameClearAnimation_;
	bool isTransitionStarted_ = false; // シーン遷移が開始されたかどうかのフラグ
};


