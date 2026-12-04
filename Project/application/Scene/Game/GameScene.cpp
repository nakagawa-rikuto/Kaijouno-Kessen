#include "GameScene.h"
// SceneManager
#include "Engine/System/Managers/SceneManager.h"
// Service
#include "Service/Camera.h"
#include "Service/Particle.h"
#include "Service/Collision.h"
#include "Service/Audio.h"
// State
#include "State/GameSceneInitializeState.h"
// Math
#include "Math/SMath.h"
#ifdef USE_IMGUI
// Service
#include "Service/Input.h"
#endif // USE_IMGUI

///-------------------------------------------/// 
/// コンストラクタ
///-------------------------------------------///
GameScene::GameScene() {
	/// ===パーティクルの読み込み=== ///
	LoadParticle();
}

///-------------------------------------------/// 
/// デストラクタ
///-------------------------------------------///
GameScene::~GameScene() {
	// BGMの停止
	//AudioService::StopSound("title");
	// Colliderのリセット
	Service::Collision::Reset();
	// Camera
	Service::Camera::Remove("Game");
	// State
	if (currentState_) {
		currentState_->Finalize();
		currentState_.reset();
	}
	// Enemy
	enemy_.reset();
	// Player
	player_.reset();
	// PlayerState の終了処理が参照するカメラは、Player の後に破棄する。
	camera_.reset();
	// Ground
	stage_.reset();
	// Entityやステージが参照するパーティクルを最後に削除する。
	Service::Particle::RemoveAllParticles();
}

///-------------------------------------------/// 
/// 初期化
///-------------------------------------------///
void GameScene::Initialize() {
	/// ===ISceneの初期化=== ///
	IScene::Initialize();

	/// ===Camera=== ///
	camera_ = std::make_unique<MiiEngine::FollowCamera>();
	camera_->Initialize();
	SetUpCamera();
	// Managerに追加,アクティブに
	Service::Camera::AddCamera("Game", camera_.get());
	Service::Camera::SetActiveCamera("Game");

	/// ===GameStage=== ///
	stage_ = std::make_unique<GameStage>();
	stage_->Initialize("Level/stage.json");

	// ColliderServiceのライト設定
	Service::Collision::SetLight(MiiEngine::LightType::HalfLambert);
	lightInfo_ = {
		.shininess = 32.0f, // 光沢度を少し高めにしてハイライトを綺麗に
		.directional = {
			.color = { 1.0f, 0.98f, 0.9f, 1.0f }, // わずかに暖かみのある色
			.direction = { -0.5f, -0.8f, 0.5f },  // 斜め少し前・上空からキャラクターを照らす向き
			.intensity = 0.8f,
		},
	};
	Service::Collision::SetLightData(lightInfo_);

	/// ===Playerの生成=== ///
	player_ = std::make_unique<Player>();
	Vector3 translation = { 0.0f, 2.0f, -30.0f };
	player_->InitGame(translation, camera_.get());
	player_->SetGroundOcean(stage_->GetGroundOcean());
	player_->SetMovementArea(stage_->GetMovementArea());

	/// ===EnemyManagerの生成=== ///
	enemy_ = std::make_unique<BossEnemy>();
	enemy_->InitGameScene({ 0.0f, 8.0f, 30.0f });
	enemy_->SetPlayer(player_.get());
	enemy_->SetGroundOcean(stage_->GetGroundOcean());

	/// ===State=== ///
	// 初期状態をInitializeStateに設定
	ChangState(std::make_unique<GameSceneInitializeState>());

	// BGMの再生
	//AudioService::StartSound("title", true);
}

///-------------------------------------------/// 
/// 更新
///-------------------------------------------///
void GameScene::Update() {
	/// ===デバック用ImGui=== ///
#ifdef USE_IMGUI
	ImGui::Begin("GameScene");
	ImGui::End();

	// Camera
	if (Service::Camera::GetActiveCamera() == camera_.get()) {
		camera_->ImGuiUpdate();
		camera_->DebugUpdate();
	} else {
		defaultCamera_->ImGuiUpdate();
		defaultCamera_->DebugUpdate();
	}

	// デバッグカメラの切り替え
	if (Service::Input::TriggerKey(DIK_TAB)) {
		if (Service::Camera::GetActiveCamera() == camera_.get()) {
			Service::Camera::SetActiveCamera("Default");
		} else {
			Service::Camera::SetActiveCamera("Game");
		}
	}

	// Player
	player_->Information();
	// Enemy
	enemy_->Information();

#endif // USE_IMGUI

	/// ===EntityのPreUpdate=== ///
	player_->PreUpdate(); // Playerの更新前処理
	enemy_->PreUpdate();  // Enemyの更新前処理

	/// ===Groundの更新=== ///
	stage_->Update(player_->GetTransform().translate);

	/// ===Stateの管理=== ///
	if (currentState_) {
		// 各Stateの更新
		currentState_->Update();
	}
}

///-------------------------------------------/// 
/// 描画
///-------------------------------------------///
void GameScene::Draw() {
	/// ===Enemy=== ///
	enemy_->Draw();

	/// ===Player=== ///
	player_->Draw();

	/// ===GameStage=== ///
	stage_->Draw();

	/// ===Stateの管理=== ///
	if (currentState_) {
		// 各Stateの更新
		currentState_->Draw();
	}
}

///-------------------------------------------/// 
/// Stateの変更処理
///-------------------------------------------///
void GameScene::ChangState(std::unique_ptr<GameSceneFadeState> newState) {
	if (currentState_) {
		// 古い状態を解放  
		currentState_->Finalize();
		currentState_.reset();
	}

	// 新しい状態をセット  
	camera_->SetLockOnTarget(std::nullopt);
	currentState_ = std::move(newState);
	// SceneManagerの設定
	currentState_->SetSceneManager(sceneManager_);
	// 新しい状態の初期化  
	currentState_->Enter(this);
}

///-------------------------------------------/// 
/// カメラの初期設定
///-------------------------------------------///
void GameScene::SetUpCamera() {
	/// ===カメラの初期設定=== ///
	// カメラの追従設定
	camera_->SetFollowCamera(MiiEngine::FollowCameraType::Orbiting);
	camera_->SetOrbitingOffset({ 0.0f, 2.0f, -40.0f });
	camera_->SetFollowSpeed(1.0f);
	camera_->SetDebugWheelZoomEnabled(false);

	// 開始演出の俯瞰ポーズ
	camera_->SetTranslate({ 0.0f, 150.0f, -140.0f });
	camera_->SetRotate(Normalize(Quaternion{ 0.5f, 0.0f, 0.0f, 1.1f }));

	// 開始演出が終わるまで追従を止める
	camera_->SetFollowEnabled(false);
}

///-------------------------------------------/// 
/// パーティクルの読み込み
///-------------------------------------------///
void GameScene::LoadParticle() {
	// Player
	Service::Particle::LoadParticleDefinition("PlayerMove.json");       // 移動時
	Service::Particle::LoadParticleDefinition("PlayerAttack.json");     // 攻撃時
	Service::Particle::LoadParticleDefinition("PlayerBeam.json");       // 遠距離攻撃時
	Service::Particle::LoadParticleDefinition("MovementBoundary.json"); // ステージの移動境界
	Service::Particle::LoadParticleDefinition("PlayerHitEffect1.json"); // 被弾時

	// Boss
	Service::Particle::LoadParticleDefinition("EnemyAttack.json");           // 攻撃時
	Service::Particle::LoadParticleDefinition("followflame.json");           // 攻撃時の追尾炎
	Service::Particle::LoadParticleDefinition("DiveArea.json");              // 危険エリア
	Service::Particle::LoadParticleDefinition("Explosion.json");             // 危険エリアの着弾時
	Service::Particle::LoadParticleDefinition("EnemyGroundSplash.json");     // 地面への着弾・着地時
	Service::Particle::LoadParticleDefinition("EnemyHitEffect.json");        // 被弾時
	Service::Particle::LoadParticleDefinition("EnemyDeathParticle.json");    // 死亡時
	Service::Particle::LoadParticleDefinition("Charge.json");                // チャージ時
}
