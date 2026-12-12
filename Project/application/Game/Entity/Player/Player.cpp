///===Include===///
// 対応するヘッダー
#include "Player.h"
// ゲーム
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
#include "Service/Audio.h"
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
// 関連ヘッダー
#include "imgui.h"
#endif // USE_IMGUI

///-------------------------------------------///
/// 追従カメラの対象をプレイヤーの位置と回転に設定する
///-------------------------------------------///
void Player::SetCameraTargetPlayer() { camera_->SetTarget(&transform_.translate, &transform_.rotate); }

///-------------------------------------------///
/// 移動可能なエリアを設定し、現在位置を範囲内に収める
///-------------------------------------------///
void Player::SetMovementArea(const MovementArea& area) {
	movementArea_ = &area;
	ConstrainPosition();
}

///-------------------------------------------///
/// プレイヤーのワールド位置を設定して移動範囲内に収める
///-------------------------------------------///
void Player::SetTranslate(const Vector3& translate) {
	GameCharacter::SetTranslate(translate);
	ConstrainPosition();
}

///-------------------------------------------///
/// 指定時間の無敵状態を開始する
///-------------------------------------------///
void Player::SetInvincibleTime(const float& time) {
	invincibleInfo_.time = time;
	invincibleInfo_.timer = invincibleInfo_.time;
}

///-------------------------------------------///
/// 指定 ID の攻撃データを探し、登録がなければ nullptr を返す
///-------------------------------------------///
const AttackData* Player::GetAttackData(int attackID) const {
	auto it = attackDataMap_.find(attackID);
	if (it != attackDataMap_.end()) {
		return &it->second;
	}
	return nullptr;
}

///-------------------------------------------///
/// 現在再生しているアニメーションが終了したかを返す
///-------------------------------------------///
bool Player::IsAnimationFinished() const {
	// AnimationModelとして取得
	auto* animModel = static_cast<MiiEngine::AnimationModel*>(object3d_->GetModelCommon());
	return animModel->IsAnimationFinished();
}

///-------------------------------------------///
/// 現在のアニメーションの正規化された進行率を返す
///-------------------------------------------///
float Player::GetAnimationNormalizeTime() const {
	// AnimationModelとして取得
	auto* animModel = static_cast<MiiEngine::AnimationModel*>(object3d_->GetModelCommon());
	return animModel->GetAnimationNormalizeTime();
}

///-------------------------------------------///
/// 現在の攻撃が近接攻撃かを返す
///-------------------------------------------///
bool Player::IsMeleeAttacking() const {
	const auto* state = dynamic_cast<const AttackState*>(currentState_.get());
	return GetActiveAttackFlag() && state && state->GetType() == AttackState::Type::Melee;
}

///-------------------------------------------///
/// 近接攻撃が選択されているときの攻撃入力を確認する
///-------------------------------------------///
bool Player::IsMeleeAttackTriggered() const {
	return !isRangedAttackSelected_ && (Service::Input::TriggerButton(0, ControllerButtonType::X) ||
		Service::Input::TriggerMouse(MouseButtonType::Left));
}

///-------------------------------------------///
/// ビームのチャージ時間を進行率として返す
///-------------------------------------------///
float Player::GetBeamChargeRatio() const {
	return (std::min)(beamChargeTime_ / parameters_.rangedAttack.chargeTime, 1.0f);
}

///-------------------------------------------///
/// 現在のステートと武器を終了し、コライダーとモデルを解放する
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
/// プレイヤーを指定位置に配置し、カメラ・武器・初期ステートを設定する
///-------------------------------------------///
void Player::InitGame(const Vector3& translate, MiiEngine::FollowCamera* camera) {
	// 初期化
	Initialize();

	// Cameraの設定
	camera_ = camera;

	// 位置の設定
	transform_.translate = translate;

	// Weaponの初期化
	weapon_ = std::make_unique<PlayerWeapon>();
	weapon_->Initialize();
	weapon_->SetUpParent(this);

	// 共通の方向光に、Player追従の弱い補助ポイントライトを加える
	constexpr Vector3 kPointLightOffset{ 0.0f, 8.0f, 0.0f };
	ConfigureCharacterLighting(kPointLightOffset);

	// パラメータの設定
	SettingParamita();

	// 初期Stateの設定
	ChangState(std::make_unique<RootState>());
}

///-------------------------------------------///
/// プレイヤーのモデルとコライダーを初期化し、近接攻撃データを読み込む
///-------------------------------------------///
void Player::Initialize() {
	// Object3dの初期化
	object3d_ = std::make_unique<Object3d>();
	object3d_->Init(std::make_unique<MiiEngine::AnimationModel>(), "AnimationPlayer");

	// プレイヤーのコライダーを初期化して登録する。
	GameCharacter::Initialize();
	name_ = MiiEngine::ColliderName::Player;
	Service::Collision::AddCollider(this);

	// OBB の半サイズを設定し、地面との判定に使う高さを共有する。
	SetHalfSize({ 1.25f, 3.0f, 1.0f });
	SetHalfSizeY(GetOBB().halfSize.y);

	// AttackDataの読み込み
	LoadAttackData(0, "Resource/Json/Attacks/PlayerAttack_0.json");
	LoadAttackData(1, "Resource/Json/Attacks/PlayerAttack_1.json");
	LoadAttackData(2, "Resource/Json/Attacks/PlayerAttack_2.json");
}

///-------------------------------------------///
/// 入力やタイマーを更新し、プレイヤーの状態に応じた行動を実行する
///-------------------------------------------///
void Player::Update() {
	// 死亡が確定したら、最初のフレームで死亡ステートへ切り替える。
	if (baseInfo_.isDead) {
		if (dynamic_cast<DeathState*>(currentState_.get()) == nullptr) {
			ChangState(std::make_unique<DeathState>());
		}
	}

	// スティック、キーボード、マウスの入力をフレーム単位で保持する。
	leftStickValue_ = Service::Input::GetLeftStickState(0);
	rightStickValue_ = Service::Input::GetRightStickState(0);
	keybordValue_ = Service::Input::GetKeybordWASDValue();
	mouseValue_ = {static_cast<float>(Service::Input::GetMouseDeltaX()), static_cast<float>(Service::Input::GetMouseDeltaY())};

	// 操作入力で近接と遠距離の攻撃を切り替え、ビームのチャージを解除する。
	if (!baseInfo_.isDead && (Service::Input::GetMouseDeltaScroll() != 0 ||
		Service::Input::TriggerButton(0, ControllerButtonType::RB))) {
		isRangedAttackSelected_ = !isRangedAttackSelected_;
		ResetBeamCharge();
		Service::Audio::StartSound(isRangedAttackSelected_ ? "WeaponSwitchRanged" : "WeaponSwitchMelee");
	}

	// タイマーを進める
	advanceTimer();

	// Stateの管理
	if (currentState_) {
		// 各Stateの更新
		currentState_->Update();
	}

	// 更新処理
	UpdateAnimation();
}

///-------------------------------------------///
/// キャラクター共通の更新と移動後の水しぶき・攻撃処理を実行する
///-------------------------------------------///
void Player::UpdateAnimation() {
	// 共通のキャラクター更新を実行し、移動前の位置を保存する。
	const Vector3 previousPosition = transform_.translate;
	GameCharacter::Update();

	// 移動ステートでは実際の移動量に応じて水しぶきを更新する。
	if (auto* moveState = dynamic_cast<MoveState*>(currentState_.get())) {
		moveState->UpdateMovementSplash(previousPosition);
	}

	// アニメーションの時刻と進行率を武器の当たり判定へ渡す。
	const auto* animation = static_cast<const MiiEngine::AnimationModel*>(object3d_->GetModelCommon());
	weapon_->UpdateAnimationAttack(animation->GetAnimationTime(), animation->GetAnimationNormalizeTime(),
		animation->IsAnimationFinished());
}

///-------------------------------------------///
/// クリア演出で設定された姿勢をモデルの描画へ反映する
///-------------------------------------------///
void Player::UpdateClearPose() {
	GetModelCommon()->MiiEngine::ModelCommon::Update();
}

///-------------------------------------------///
/// プレイヤーのモデルと武器を描画する
///-------------------------------------------///
void Player::Draw(MiiEngine::BlendMode mode) {
	// 攻撃中の武器を描画する。
	weapon_->Draw(mode);

	// プレイヤー本体を描画する。
	GameCharacter::Draw(mode);
}

///-------------------------------------------///
/// プレイヤーのライト情報と調整項目を ImGui に表示する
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
/// 共通の衝突処理を実行し、敵の武器や弾による被弾を処理する
///-------------------------------------------///
void Player::OnCollision(MiiEngine::Collider* collider) {
	// GameCharacterの衝突
	GameCharacter::OnCollision(collider);

	// Colliderによって処理を変更
	if (collider->GetColliderName() == MiiEngine::ColliderName::EnemyWeapon || collider->GetColliderName() == MiiEngine::ColliderName::EnemyBullet) {
		ReceiveDamage(1, collider->GetTransform().translate);
	}
}

///-------------------------------------------///
/// 無敵状態などを確認し、HP 減少・ノックバック・被弾演出を適用する
///-------------------------------------------///
bool Player::ReceiveDamage(uint32_t amount, const Vector3& sourcePosition) {
	if (amount == 0 || invincibleInfo_.isFlag || baseInfo_.isDead) {
		return false;
	}

	// 被弾をカメラの揺れで表現する。
	if (camera_) {
		camera_->StartShake(kHitShakeIntensity, kHitShakeDuration);
	}

	// 攻撃元から離れる向きで被弾ステートを開始する。
	const Vector3 knockbackDirection = transform_.translate - sourcePosition;
	ChangState(std::make_unique<HitReactionState>(knockbackDirection));
	Service::Particle::Emit("PlayerHitEffect1", transform_.translate);
	Service::Audio::StartSound("PlayerHit");

	// HP を減らし、連続被弾を防ぐ無敵時間を開始する。
	baseInfo_.HP = amount >= baseInfo_.HP ? 0 : baseInfo_.HP - amount;
	SetInvincibleTime(kHitInvincibleDuration);
	return true;
}

///-------------------------------------------///
/// 指定した名前のアニメーションをループ設定付きで再生する
///-------------------------------------------///
void Player::PlayAnimation(const std::string& animationName, bool isLoop) {
	// AnimationModelとして取得
	auto* animModel = static_cast<MiiEngine::AnimationModel*>(object3d_->GetModelCommon());

	// Animationをセット
	animModel->SetAnimation(animationName, isLoop);
}

///-------------------------------------------///
/// 移動・回避・被弾と無敵時間、HP の初期値を設定する
///-------------------------------------------///
void Player::SettingParamita() {
	// パラメーターの調整
	// MoveComponentのパラメーター設定
	parameters_.move.speed = 0.2f;
	parameters_.move.rotationSpeed = 10.0f;
	parameters_.move.deceleration = 0.85f;

	// DodgeComponentのパラメーター設定
	parameters_.dodge.speed = 20.0f;
	parameters_.dodge.activeTime = 0.3f;
	parameters_.dodge.coolTime = 1.0f;
	parameters_.dodge.invincibleTime = 0.01f;

	// HitReactionComponentのパラメーター設定
	parameters_.hitReaction.knockbackSpeed = 1.5f;

	parameters_.rangedAttack.chargeTime = 5.0f;
	parameters_.rangedAttack.range = 200.0f;
	parameters_.rangedAttack.recoveryTime = 2.0f;
	parameters_.rangedAttack.damage = 10;

	// 無敵情報の設定
	invincibleInfo_.isFlag = true; // このフラグをtrueにすると落ちない、falseにするとゲーム開始時から落ちる。

	// HPの設定
	baseInfo_.HP = 20;
}

///-------------------------------------------///
/// 攻撃データを JSON から読み込み、指定 ID で登録する
///-------------------------------------------///
void Player::LoadAttackData(int attackID, const std::string& filePath) {
	AttackData data;
	if (AttackDataSerializer::LoadFromJson(data, filePath)) {
		data.attackID = attackID; // 読み込んだデータに攻撃IDを設定
		attackDataMap_[attackID] = data;
	}
}

///-------------------------------------------///
/// 無敵時間と回避のクールダウンを進める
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
/// 現在のステートを終了し、次のステートを開始する
///-------------------------------------------///
void Player::ChangState(std::unique_ptr<PlayerState> newState) {
	// 待機と移動以外へ切り替えるときはビームのチャージを解除する。
	if (!dynamic_cast<RootState*>(newState.get()) && !dynamic_cast<MoveState*>(newState.get())) {
		ResetBeamCharge();
	}

	if (currentState_) {
		// 古い状態を解放
		currentState_->Finalize();
		currentState_.reset();
	}

	// 次のステートに切り替えて開始処理を呼ぶ。
	currentState_ = std::move(newState);
	currentState_->Enter(this, camera_);
}

///-------------------------------------------///
/// 攻撃入力に応じて近接攻撃またはビームのチャージと発射を処理する
///-------------------------------------------///
bool Player::TryStartAttack() {
	// 近接攻撃の入力ならすぐに攻撃ステートを開始する。
	if (IsMeleeAttackTriggered()) {
		ChangState(std::make_unique<AttackState>());
		return true;
	}

	if (!isRangedAttackSelected_) {
		return false;
	}

	// 遠距離攻撃の入力が始まったらチャージ状態にする。
	if (Service::Input::TriggerMouse(MouseButtonType::Left) || Service::Input::TriggerButton(0, ControllerButtonType::X)) {
		isChargingBeam_ = true;
	}
	if (!isChargingBeam_) {
		return false;
	}

	// ボタンを押している間、上限までチャージ時間を積算する。
	const float chargeTime = parameters_.rangedAttack.chargeTime;
	if (Service::Input::PushMouse(MouseButtonType::Left) || Service::Input::PushButton(0, ControllerButtonType::X)) {
		beamChargeTime_ = (std::min)(beamChargeTime_ + baseInfo_.deltaTime, chargeTime);
		return false;
	}

	// 満充電でボタンを離した場合にビーム攻撃を開始する。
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
/// チャージ時間とチャージ中のフラグをリセットする
///-------------------------------------------///
void Player::ResetBeamCharge() {
	isChargingBeam_ = false;
	beamChargeTime_ = 0.0f;
}

///-------------------------------------------///
/// ビームの発射位置を記録して発射イベントを予約する
///-------------------------------------------///
void Player::QueueBeamShot() {
	beamShotOrigin_ = transform_.translate;
}

///-------------------------------------------///
/// 予約されたビームの発射位置を取り出し、予約を解除する
///-------------------------------------------///
std::optional<Vector3> Player::ConsumeBeamShot() {
	return std::exchange(beamShotOrigin_, std::nullopt);
}

///-------------------------------------------///
/// 移動範囲が設定されていれば現在位置を範囲内に収める
///-------------------------------------------///
void Player::ConstrainPosition() {
	if (movementArea_) {
		movementArea_->Constrain(transform_.translate, baseInfo_.velocity);
	}
}
