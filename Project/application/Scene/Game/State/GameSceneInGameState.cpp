///===Include===///
// 対応するヘッダー
#include "GameSceneInGameState.h"
// サービス
#include "Service/Audio.h"
// SceneManager
#include "Engine/System/Managers/SceneManager.h"
// GameScene
#include "application/Scene/Game/GameScene.h"
// State
#include "GameSceneGameOverAnimationState.h"
#include "GameSceneGameClearState.h"
#include "GameSceneExitState.h"
// Service
#include "Service/Camera.h"
#include "Service/Input.h"
#include "Service/DeltaTime.h"
#include "Service/Particle.h"
// エンジン
#include "Engine/Graphics/Particle/ParticleSetUp.h"
// 数学
#include "Math/sMath.h"
#include "Math/MatrixMath.h"
// C++ 標準ライブラリ
#include <algorithm>
#include <cmath>
#include <optional>

namespace {
	struct RayBoxIntersection {
		float enter;
		float exit;
	};

	///-------------------------------------------///
	/// OBBを構成する3組の平行面で、レイが箱の内部を通る区間を絞り込む。
	///-------------------------------------------///
	std::optional<RayBoxIntersection> IntersectRayWithBox(const Vector3& origin, const Vector3& direction,
		float range, const MiiEngine::OBB& box) {
		// レイの始点をボックス中心からの相対位置に変換する。
		const Vector3 offset = origin - box.center;
		const float halfSizes[] = { box.halfSize.x, box.halfSize.y, box.halfSize.z };
		float enter = 0.0f;
		float exit = range;
		for (int i = 0; i < 3; ++i) {
			const float position = Dot(offset, box.axis[i]);
			const float speed = Dot(direction, box.axis[i]);
			if (std::abs(speed) < 0.000001f) {
				if (std::abs(position) > halfSizes[i]) {
					return std::nullopt;
				}
				continue;
			}
			const float first = (-halfSizes[i] - position) / speed;
			const float second = (halfSizes[i] - position) / speed;
			enter = (std::max)(enter, (std::min)(first, second));
			exit = (std::min)(exit, (std::max)(first, second));
			if (enter > exit) {
				return std::nullopt;
			}
		}
		return RayBoxIntersection{ enter, exit };
	}
}

///-------------------------------------------///
/// デストラクタ
///-------------------------------------------///
GameSceneInGameState::~GameSceneInGameState() {
	optionUI_.reset();
	ui_.reset();
}

///-------------------------------------------///
/// 初期化処理
///-------------------------------------------///
void GameSceneInGameState::Enter(GameScene* gameScene) {
	Service::Audio::StartSound("game", true);
	constexpr float kBgmVolume = 0.4f;
	Service::Audio::VolumeSound("game", kBgmVolume);

	// ゲームシーンのポインタを保存
	gameScene_ = gameScene;

	/// ===GameSceneUI=== ///
	ui_ = std::make_unique<GameSceneUI>();
	ui_->Initialize(gameScene_->GetPlayer(), gameScene_->GetEnemy());
	ui_->Update();

	/// ===OptionUI=== ///
	optionUI_ = std::make_unique<OptionUI>();
	optionUI_->Initialize(OptionUI::Context::Game);
	isOptionActive_ = false;

	constexpr float kFollowSpeed = 1.0f;
	gameScene_->GetCamera()->SetFollowSpeed(kFollowSpeed);
}

///-------------------------------------------///
/// 更新処理
///-------------------------------------------///
void GameSceneInGameState::Update() {
	ui_->UpdateInputGuides();

	/// ===OptionUI=== ///
	if (isOptionActive_) {
		const auto action = optionUI_->Update();
		if (action == OptionUI::Action::Close) {
			Service::DeltaTime::SetDeltaTime(deltaTimeBeforePause_);
			isOptionActive_ = false;
		} else if (action == OptionUI::Action::ReturnToTitle) {
			gameScene_->ChangState(std::make_unique<GameSceneExitState>());
		}
		return;
	}
	if (Service::Input::TriggerButton(0, ControllerButtonType::Start) || Service::Input::TriggerKey(DIK_ESCAPE)) {
		deltaTimeBeforePause_ = Service::DeltaTime::GetDeltaTime();
		Service::DeltaTime::SetDeltaTime(0.0f);
		isOptionActive_ = true;
		Service::Audio::StopSound("BossAirMove");
		gameScene_->GetPlayer()->ResetBeamCharge();
		ui_->Update();
		optionUI_->Open();
		return;
	}

	/// ===Gameの更新処理=== ///
	gameScene_->GetEnemy()->Update();
	UpdateCameraLockOn();
	auto* player = gameScene_->GetPlayer();
	player->Update();
	const auto shot = player->ConsumeBeamShot();
	if (shot) {
		Service::Audio::StartSound("PlayerBeam");
		ResolveBeamShot(*shot);
	}
	ui_->Update(shot.has_value());

	/// ===Stateの移動=== ///
	// Playerが死亡しているか確認
	if (gameScene_->GetPlayer()->GetIsDead()) {
		// ゲームオーバーアニメーション状態に変更
		gameScene_->ChangState(std::make_unique<GameSceneGameOverAnimationState>());
	} else if (gameScene_->GetEnemy()->GetIsDead()) {
		// ゲームクリアアニメーション状態に変更
		gameScene_->ChangState(std::make_unique<GameSceneGameClearState>());
	}
}

///-------------------------------------------///
/// プレイヤーとボスの状態に応じてカメラのロックオンを更新する。
///-------------------------------------------///
void GameSceneInGameState::UpdateCameraLockOn() {
	// プレイヤーと敵の生存状態を確認してロックオン先を決める。
	auto* camera = gameScene_->GetCamera();
	const auto* enemy = gameScene_->GetEnemy();
	if (enemy->GetIsDead() || gameScene_->GetPlayer()->GetIsDead()) {
		camera->SetLockOnTarget(std::nullopt);
		return;
	}

	// 操作入力でロックオンの有効状態を切り替える。
	bool lockOn = camera->HasLockOnTarget();
	if (Service::Camera::GetActiveCamera() == camera &&
		(Service::Input::TriggerKey(DIK_Q) || Service::Input::TriggerButton(0, ControllerButtonType::RightStick))) {
		lockOn = !lockOn;
	}

	// ロックオン中はボスの当たり判定の中心を注視する。
	if (lockOn) {
		camera->SetLockOnTarget(enemy->GetOBB().center);
	} else {
		camera->SetLockOnTarget(std::nullopt);
	}
}

///-------------------------------------------///
/// ビームの当たり判定を行い、命中した対象にダメージを適用する。
///-------------------------------------------///
void GameSceneInGameState::ResolveBeamShot(const Vector3& origin) {
	auto* player = gameScene_->GetPlayer();
	auto* enemy = gameScene_->GetEnemy();
	const auto& beam = player->GetParameters().rangedAttack;
	auto* camera = Service::Camera::GetActiveCamera();
	const auto box = enemy->GetOBB();
	const auto lockTarget = camera == gameScene_->GetCamera()
		? gameScene_->GetCamera()->GetLockOnTarget() : std::nullopt;

	// カメラの前方から狙い先を決め、ロックオン中はその対象を優先する。
	const auto& cameraWorld = camera->GetWorldMatrix();
	const Vector3 cameraOrigin = Math::TransformCoordinates(Vector3{}, cameraWorld);
	constexpr Vector3 kCameraForward{ 0.0f, 0.0f, 1.0f };
	const Vector3 cameraForward = Normalize(
		Math::TransformCoordinates(kCameraForward, cameraWorld) - cameraOrigin);
	Vector3 target;
	if (lockTarget) {
		target = *lockTarget;
	} else {
		const float viewRange = beam.range + Length(origin - cameraOrigin);
		const auto cameraHit = IntersectRayWithBox(cameraOrigin, cameraForward, viewRange, box);
		const float aimDistance = cameraHit ? (cameraHit->enter + cameraHit->exit) * 0.5f : viewRange;
		target = cameraOrigin + cameraForward * aimDistance;
	}

	// 発射方向を求め、プレイヤーの向きをビームに合わせる。
	const Vector3 toTarget = target - origin;
	const float targetDistance = Length(toTarget);
	const Vector3 direction = targetDistance > 0.0001f ? toTarget / targetDistance : cameraForward;
	const float horizontalLength = std::hypot(direction.x, direction.z);
	const float yaw = horizontalLength > 0.0001f ? std::atan2(direction.x, direction.z) : 0.0f;
	if (horizontalLength > 0.0001f) {
		constexpr Vector3 kUpAxis{ 0.0f, 1.0f, 0.0f };
		player->SetRotate(Math::MakeRotateAxisAngle(kUpAxis, yaw));
	}

	// ロックオンした相手への発射は命中扱いにする。フリーエイムは射程内で当たり判定を行う。
	const auto hit = lockTarget ? std::nullopt : IntersectRayWithBox(origin, direction, beam.range, box);
	const float beamLength = lockTarget ? targetDistance : hit ? hit->enter : beam.range;
	if (beamLength > 0.0001f) {
		// 円柱はローカルの+Y方向に伸びる。発射方向へ回転し、終点までの長さに合わせる。
		const float pitch = std::atan2(horizontalLength, direction.y);
		Service::Particle::Emit("PlayerBeam", origin,
			{ 1.0f, beamLength / MiiEngine::ParticleSetUp::kCylinderHeight, 1.0f }, Vector3{ pitch, yaw, 0.0f });
	}
	if (lockTarget || hit) {
		enemy->ReceiveDamage(beam.damage, origin);
	}
}

///-------------------------------------------///
/// 描画処理
///-------------------------------------------///
void GameSceneInGameState::Draw() {
	const auto* camera = gameScene_->GetCamera();
	const auto lockTarget = Service::Camera::GetActiveCamera() == camera
		? camera->GetLockOnTarget() : std::nullopt;
	ui_->UpdateAim(lockTarget, !isOptionActive_);
}

///-------------------------------------------///
/// 終了処理
///-------------------------------------------///
void GameSceneInGameState::Finalize() {
	Service::Audio::StopSound("game");
	Service::Audio::StopSound("BossAirMove");
	if (isOptionActive_) {
		Service::DeltaTime::SetDeltaTime(deltaTimeBeforePause_);
		isOptionActive_ = false;
	}
	ui_.reset();
	optionUI_.reset();
	GameSceneFadeState::Finalize();
}
