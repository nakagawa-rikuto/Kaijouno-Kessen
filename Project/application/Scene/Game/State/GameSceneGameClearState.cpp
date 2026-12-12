///===Include===///
// 対応するヘッダー
#include "GameSceneGameClearState.h"
// サービス
#include "Service/Audio.h"
// GameScene
#include "application/Scene/Game/GameScene.h"
// SceneManager
#include "Engine/System/Managers/SceneManager.h"
// Service
#include "Service/Camera.h"
#include "Service/Collision.h"

///-------------------------------------------///
/// 初期化処理
///-------------------------------------------///
void GameSceneGameClearState::Enter(GameScene* gameScene) {
	Service::Audio::StartSound("GameClear");

	// ゲームシーンのポインタを保存
	gameScene_ = gameScene;

	auto* player = gameScene_->GetPlayer();
	player->GetWeapon()->EndAttack();
	Service::Collision::RemoveCollider(player);
	Service::Camera::SetActiveCamera("Game");
	gameClearAnimation_.Initialize(*player, *gameScene_->GetCamera());
}

///-------------------------------------------///
/// 更新処理
///-------------------------------------------///
void GameSceneGameClearState::Update() {
	if (Service::Camera::GetActiveCamera() != gameScene_->GetCamera()) {
		Service::Camera::SetActiveCamera("Game");
	}
	gameClearAnimation_.Update();

	// EnemyManagerの更新
	gameScene_->GetEnemy()->UpdateAnimation();
	gameScene_->GetPlayer()->UpdateClearPose();
	if (gameClearAnimation_.IsCompleted() && !isTransitionStarted_) {
		// 正面での停止時間が終わってからフェードアウトする。
		constexpr float kFadeOutDuration = 1.0f;
		sceneManager_->StartFadeOut(TransitionType::BlackOut, kFadeOutDuration);
		isTransitionStarted_ = true;
	}

	/// ===シーンの切り替え=== ///
	if (isTransitionStarted_ && sceneManager_->GetTransitionFinished()) {
		// タイトルへ遷移
		sceneManager_->ChangeScene(MiiEngine::SceneType::Title);
	}
}

///-------------------------------------------///
/// 描画処理
///-------------------------------------------///
void GameSceneGameClearState::Draw() {}
