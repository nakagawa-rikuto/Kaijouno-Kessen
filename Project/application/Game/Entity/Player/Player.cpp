#include "Player.h"
#include "application/Game/Object/MovementArea.h"
// AttackDataSerializer
#include "Engine/System/Editor/Attack/AttackDataSerializer.h"
// Camera
#include "Engine/Camera/FollowCamera.h"
// State
#include "State/RootState.h"
#include "State/MoveState.h"
#include "State/AttackState.h"
#include "State/HitReactionState.h"
#include "State/DeathState.h"
// Service
#include "Service/Input.h"
#include "Service/Camera.h"
#include "Service/Collision.h"
#include "Service/Particle.h"
// C++
#include <algorithm>
#include <utility>
// Math
#include "Math/sMath.h"
// ImGui
#ifdef USE_IMGUI
#include "imgui.h"
#endif // USE_IMGUI

///-------------------------------------------/// 
/// デストラクタ
///-------------------------------------------///
Player::~Player() {
	// Stateの解放
	currentState_->Finalize();
	currentState_.reset();
	// weaponの解放
	weapon_.reset();
	// Colliderの削除
	Service::Collision::RemoveCollider(this);
	// Object3dの解放
	object3d_.reset();
}

///-------------------------------------------/// 
/// Getter
///-------------------------------------------///
// 攻撃データをIDで取得できるようにする
const AttackData* Player::GetAttackData(int attackID) const {
	auto it = attackDataMap_.find(attackID);
	if (it != attackDataMap_.end()) {
		return &it->second;
	}
	return nullptr;
}

///-------------------------------------------/// 
/// Setter
///-------------------------------------------///
// Cameraの追従対象としてPlayerを設定
void Player::SetCameraTargetPlayer() { camera_->SetTarget(&transform_.translate, &transform_.rotate); }
void Player::SetMovementArea(const MovementArea& area) {
	movementArea_ = &area;
	ConstrainPosition();
}
// Playerの位置を設定し、移動範囲内に制約する
void Player::SetTranslate(const Vector3& translate) {
	GameCharacter::SetTranslate(translate);
	ConstrainPosition();
}
// 無敵時間の設定
void Player::SetInvincibleTime(const float& time) {
	invincibleInfo_.time = time;
	invincibleInfo_.timer = invincibleInfo_.time;
}

///-------------------------------------------/// 
/// Game開始時の初期化
///-------------------------------------------///
void Player::InitGame(const Vector3& translate, MiiEngine::FollowCamera* camera) {
	/// ===初期化=== ///
	Initialize();

	// Cameraの設定
	camera_ = camera;

	/// ===位置の設定=== ///
	transform_.translate = translate;

	/// ===Weaponの初期化=== ///
	weapon_ = std::make_unique<PlayerWeapon>();
	weapon_->Initialize();
	weapon_->SetUpParent(this);

	// 共通の方向光に、Player追従の弱い補助ポイントライトを加える
	ConfigureCharacterLighting({ 0.0f, 8.0f, 0.0f });

	/// ===パラメータの設定=== ///
	SettingParamita();

	/// ===初期Stateの設定=== ///
	ChangState(std::make_unique<RootState>());
}

///-------------------------------------------/// 
/// 初期化
///-------------------------------------------///
void Player::Initialize() {
	// Object3dの初期化
	object3d_ = std::make_unique<Object3d>();
	object3d_->Init(std::make_unique<MiiEngine::AnimationModel>(), "AnimationPlayer");

	// GameCharacterの設定
	GameCharacter::Initialize();
	name_ = MiiEngine::ColliderName::Player;
	// コライダーに追加
	Service::Collision::AddCollider(this);
	// OBBの設定
	SetHalfSize({ 1.25f, 3.0f, 1.0f });
	// 地面との衝突処理のために半サイズYをGroundInfoにセット
	SetHalfSizeY(GetOBB().halfSize.y);

	/// ===AttackDataの読み込み=== ///
	LoadAttackData(0, "Resource/Json/Attacks/PlayerAttack_0.json");
	LoadAttackData(1, "Resource/Json/Attacks/PlayerAttack_1.json");
	LoadAttackData(2, "Resource/Json/Attacks/PlayerAttack_2.json");
}


///-------------------------------------------/// 
/// 更新
///-------------------------------------------///
void Player::Update() {

	// 死亡時の処理
	if (baseInfo_.isDead) {
		// currentState_がDeathStateでない場合、DeathStateに変更する
		if (dynamic_cast<DeathState*>(currentState_.get()) == nullptr) {
			ChangState(std::make_unique<DeathState>());
		}
	}

	/// ===入力値の取得=== ///
	leftStickValue_ = Service::Input::GetLeftStickState(0);
	rightStickValue_ = Service::Input::GetRightStickState(0);
	keybordValue_ = Service::Input::GetKeybordWASDValue();
	mouseValue_ = {static_cast<float>(Service::Input::GetMouseDeltaX()), static_cast<float>(Service::Input::GetMouseDeltaY())};

	if (!baseInfo_.isDead && (Service::Input::GetMouseDeltaScroll() != 0 ||
		Service::Input::TriggerButton(0, ControllerButtonType::Y))) {
		isRangedAttackSelected_ = !isRangedAttackSelected_;
		ResetBeamCharge();
	}

	/// ===タイマーを進める=== ///
	advanceTimer();

	/// ===Stateの管理=== ///
	if (currentState_) {
		// 各Stateの更新
		currentState_->Update();
	}

	/// ===更新処理=== ///
	UpdateAnimation();
}

///-------------------------------------------/// 
/// 開始アニメーション時の更新
///-------------------------------------------///
void Player::UpdateAnimation() {
	const Vector3 previousPosition = transform_.translate;
	GameCharacter::Update();
	if (auto* moveState = dynamic_cast<MoveState*>(currentState_.get())) {
		moveState->UpdateMovementSplash(previousPosition);
	}
	const auto* animation = static_cast<const MiiEngine::AnimationModel*>(object3d_->GetModelCommon());
	weapon_->UpdateAnimationAttack(animation->GetAnimationTime(), animation->GetAnimationNormalizeTime(),
		animation->IsAnimationFinished());
}

void Player::UpdateClearPose() {
	GetModelCommon()->MiiEngine::ModelCommon::Update();
}

///-------------------------------------------///  
/// 描画
///-------------------------------------------///
void Player::Draw(MiiEngine::BlendMode mode) {

	/// ===Weapon=== ///
	weapon_->Draw(mode);

	/// ===SphereColliderの描画=== ///
	GameCharacter::Draw(mode);
}


///-------------------------------------------/// 
/// ImGui
///-------------------------------------------///
void Player::Information() {
#ifdef USE_IMGUI
	ImGui::Begin("Player");
	GameCharacter::Information();		// 親クラスの情報表示
	// LightInfoの情報表示
	ImGui::DragFloat("光沢度", &baseInfo_.lightInfo_.shininess, 0.01f);
	if (ImGui::TreeNode("Point")) {
		ImGui::ColorEdit3("ライトの色", &baseInfo_.lightInfo_.point.color.x);
		ImGui::DragFloat3("ライトの位置", &baseInfo_.lightInfo_.point.position.x, 0.01f);
		ImGui::DragFloat("ライトの強さ", &baseInfo_.lightInfo_.point.intensity, 0.01f);	
		ImGui::DragFloat("ライトの半径", &baseInfo_.lightInfo_.point.radius, 0.01f);
		ImGui::DragFloat("ライトの減衰率", &baseInfo_.lightInfo_.point.decay, 0.01f);
		ImGui::TreePop();
	}
	ImGui::DragFloat("無敵時間", &invincibleInfo_.timer, 0.01f);
	weapon_->Information();         // Weaponの情報表示
	ImGui::End();
#endif // USE_IMGUI
}


///-------------------------------------------/// 
/// 衝突
///-------------------------------------------///
void Player::OnCollision(MiiEngine::Collider* collider) {

	/// ===GameCharacterの衝突=== ///
	GameCharacter::OnCollision(collider);

	// Colliderによって処理を変更
	if (collider->GetColliderName() == MiiEngine::ColliderName::EnemyWeapon || collider->GetColliderName() == MiiEngine::ColliderName::EnemyBullet) {
		ReceiveDamage(1, collider->GetTransform().translate);
	}
}

bool Player::ReceiveDamage(uint32_t amount, const Vector3& sourcePosition) {
	if (amount == 0 || invincibleInfo_.isFlag || baseInfo_.isDead) {
		return false;
	}

	if (camera_) {
		camera_->StartShake(1.2f, 1.0f);
	}

	const Vector3 knockbackDirection = transform_.translate - sourcePosition;
	ChangState(std::make_unique<HitReactionState>(knockbackDirection));
	Service::Particle::Emit("PlayerHitEffect1", transform_.translate);
	baseInfo_.HP = amount >= baseInfo_.HP ? 0 : baseInfo_.HP - amount;
	SetInvincibleTime(0.5f);
	return true;
}

///-------------------------------------------/// 
/// Animation
///-------------------------------------------///
// アニメーションの再生
void Player::PlayAnimation(const std::string& animationName, bool isLoop) {
	// AnimationModelとして取得
	auto* animModel = static_cast<MiiEngine::AnimationModel*>(object3d_->GetModelCommon());
	// Animationをセット
	animModel->SetAnimation(animationName, isLoop);
}
// 現在再生中のアニメーションが終了したか
bool Player::IsAnimationFinished() const {
	// AnimationModelとして取得
	auto* animModel = static_cast<MiiEngine::AnimationModel*>(object3d_->GetModelCommon());
	return animModel->IsAnimationFinished();
}
// アニメーションの進捗
float Player::GetAnimationNormalizeTime() const {
	// AnimationModelとして取得
	auto* animModel = static_cast<MiiEngine::AnimationModel*>(object3d_->GetModelCommon());
	return animModel->GetAnimationNormalizeTime();
}

///-------------------------------------------/// 
/// Paramitaの設定
///-------------------------------------------///
void Player::SettingParamita() {

	/// ===パラメーターの調整=== ///
	// MoveComponentのパラメーター設定
	parameters_.move.speed = 0.4f;
	parameters_.move.rotationSpeed = 10.0f;
	parameters_.move.deceleration = 0.85f;
	// DodgeComponentのパラメーター設定
	parameters_.dodge.speed = 20.0f;
	parameters_.dodge.activeTime = 0.3f;
	parameters_.dodge.coolTime = 1.0f;
	parameters_.dodge.invincibleTime = 0.01f;
	// HitReactionComponentのパラメーター設定
	parameters_.hitReaction.knockbackSpeed = 1.5f;

	// 無敵情報の設定
	invincibleInfo_.isFlag = true; // このフラグをtrueにすると落ちない、falseにするとゲーム開始時から落ちる。

	// HPの設定
	baseInfo_.HP = 8;
}

///-------------------------------------------/// 
/// 攻撃データの読み込み
///-------------------------------------------///
void Player::LoadAttackData(int attackID, const std::string& filePath) {
	AttackData data;
	if (AttackDataSerializer::LoadFromJson(data, filePath)) {
		data.attackID = attackID; // 読み込んだデータに攻撃IDを設定
		attackDataMap_[attackID] = data;
	}
}

///-------------------------------------------/// 
/// 時間を進める
///-------------------------------------------///
void Player::advanceTimer() {

	// 無敵タイマーを進める
	if (invincibleInfo_.timer > 0.0f) {
		invincibleInfo_.timer -= baseInfo_.deltaTime;
		invincibleInfo_.isFlag = true;
	} else {
		invincibleInfo_.isFlag = false;
	}

	// 回避タイマーの更新
	if (coolDownInfo_.timer > 0.0f) {
		coolDownInfo_.timer -= baseInfo_.deltaTime;
	}
}

///-------------------------------------------/// 
/// Stateの変更
///-------------------------------------------///
void Player::ChangState(std::unique_ptr<PlayerState> newState) {
	if (!dynamic_cast<RootState*>(newState.get()) && !dynamic_cast<MoveState*>(newState.get())) {
		ResetBeamCharge();
	}

	if (currentState_) {
		// 古い状態を解放  
		currentState_->Finalize();
		currentState_.reset();
	}

	// 新しい状態をセット  
	currentState_ = std::move(newState);
	// 新しい状態の初期化  
	currentState_->Enter(this, camera_);
}

///-------------------------------------------/// 
/// 攻撃のトリガー判定
///-------------------------------------------///
bool Player::IsMeleeAttacking() const {
	const auto* state = dynamic_cast<const AttackState*>(currentState_.get());
	return GetActiveAttackFlag() && state && state->GetType() == AttackState::Type::Melee;
}

bool Player::IsMeleeAttackTriggered() const {
	return !isRangedAttackSelected_ && (Service::Input::TriggerButton(0, ControllerButtonType::X) ||
		Service::Input::TriggerMouse(MouseButtonType::Left));
}

///-------------------------------------------/// 
/// ビーム攻撃のチャージと発射
///-------------------------------------------///
bool Player::TryStartAttack() {
	if (IsMeleeAttackTriggered()) {
		ChangState(std::make_unique<AttackState>());
		return true;
	}

	if (!isRangedAttackSelected_) {
		return false;
	}

	if (Service::Input::TriggerMouse(MouseButtonType::Left) || Service::Input::TriggerButton(0, ControllerButtonType::X)) {
		isChargingBeam_ = true;
	}
	if (!isChargingBeam_) {
		return false;
	}

	const float chargeTime = parameters_.rangedAttack.chargeTime;
	if (Service::Input::PushMouse(MouseButtonType::Left) || Service::Input::PushButton(0, ControllerButtonType::X)) {
		beamChargeTime_ = (std::min)(beamChargeTime_ + baseInfo_.deltaTime, chargeTime);
		return false;
	}

	const bool fire = (Service::Input::ReleaseMouse(MouseButtonType::Left) ||
		Service::Input::ReleaseButton(0, ControllerButtonType::X)) &&
		beamChargeTime_ >= chargeTime - 0.00001f;
	ResetBeamCharge();
	if (fire) {
		ChangState(std::make_unique<AttackState>(AttackState::Type::Beam));
	}
	return fire;
}

///-------------------------------------------/// 
/// ビーム攻撃のチャージ状態を取得
///-------------------------------------------///
float Player::GetBeamChargeRatio() const {
	return (std::min)(beamChargeTime_ / parameters_.rangedAttack.chargeTime, 1.0f);
}

///-------------------------------------------/// 
/// ビーム攻撃のチャージ状態を取得
///-------------------------------------------///
void Player::ResetBeamCharge() {
	isChargingBeam_ = false;
	beamChargeTime_ = 0.0f;
}

///-------------------------------------------/// 
/// ビーム攻撃の発射位置を設定
///-------------------------------------------///
void Player::QueueBeamShot() {
	beamShotOrigin_ = transform_.translate;
}

///-------------------------------------------/// 
/// ビーム攻撃の発射位置を取得
///-------------------------------------------///
std::optional<Vector3> Player::ConsumeBeamShot() {
	return std::exchange(beamShotOrigin_, std::nullopt);
}

///-------------------------------------------/// 
/// エリアの衝突処理
///-------------------------------------------///
void Player::ConstrainPosition() {
	if (movementArea_) {
		movementArea_->Constrain(transform_.translate, baseInfo_.velocity);
	}
}
