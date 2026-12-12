///===Include===///
// 対応するヘッダー
#include "DeathState.h"

///-------------------------------------------///
/// プレイヤーとカメラを参照し、死亡ステートを開始する
///-------------------------------------------///
void DeathState::Enter(Player* player, MiiEngine::CameraCommon* camera) {
	player_ = player;
	camera_ = camera;
}

///-------------------------------------------///
/// 死亡後の水平移動を徐々に減速させる
///-------------------------------------------///
void DeathState::Update() {
	// 減速処理
	PlayerState::ApplyDeceleration(decelerationRate_);
}

///-------------------------------------------///
/// 死亡ステートが保持するプレイヤーとカメラへの参照を解除する
///-------------------------------------------///
void DeathState::Finalize() {
	PlayerState::Finalize();
}
