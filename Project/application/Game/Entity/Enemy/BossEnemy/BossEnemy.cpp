#include "BossEnemy.h"
// Object3D
#include "application/Drawing/3d/Object3d.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// Service
#include "Service/Particle.h"
// State
#include "State/Move/BossMoveState.h"
#include "State/HItReaction/BossHitReactionState.h"
#include <algorithm>
// ImGui
#ifdef USE_IMGUI
#include <imgui.h>
#include <span>
#include "Math/sMath.h"
#include "State/Attack/Close/BossDiveAttackState.h"
#include "State/Attack/Close/BossDownwarAttackState.h"
#include "State/Attack/Close/BossJumpSmashAttackState.h"
#include "State/Attack/Close/BossRotateAttackState.h"
#include "State/Attack/Long/BossDangerAreaAttackState.h"
#include "State/Attack/Long/BossMissileAttackState.h"
#include "State/Attack/Long/BossOrbitingOrbsState.h"
#include "State/Attack/Long/BossParabolicShotState.h"

namespace {
	using BossComponent::Attack;

	struct DebugAttack {
		const char* name;
		Attack attack;
		std::unique_ptr<BossState> (*createState)();
	};

	template<class State>
	std::unique_ptr<BossState> CreateAttackState() {
		return std::make_unique<State>();
	}

	constexpr DebugAttack kAirAttacks[] = {
		{ "ダイブ攻撃", Attack::Dive, CreateAttackState<BossDiveAttackState> },
		{ "危険エリア攻撃", Attack::DangerArea, CreateAttackState<BossDangerAreaAttackState> },
		{ "ミサイル攻撃", Attack::Missile, CreateAttackState<BossMissileAttackState> },
	};
	constexpr DebugAttack kGroundAttacks[] = {
		{ "回転攻撃", Attack::Rotate, CreateAttackState<BossRotateAttackState> },
		{ "振り下ろし攻撃", Attack::DownwardSwing, CreateAttackState<BossDownwarAttackState> },
		{ "放物線攻撃", Attack::ParabolicShot, CreateAttackState<BossParabolicShotState> },
		{ "周回攻撃", Attack::OrbitingOrbs, CreateAttackState<BossOrbitingOrbsState> },
		{ "ダイブ攻撃", Attack::Dive, CreateAttackState<BossDiveAttackState> },
		{ "ジャンプ叩きつけ攻撃", Attack::JumpSmash, CreateAttackState<BossJumpSmashAttackState> },
	};

	void ShowVector3(const char* label, const Vector3& value) {
		ImGui::Text("%s: (%.2f, %.2f, %.2f)", label, value.x, value.y, value.z);
	}
}
#endif // USE_IMGUI

///-------------------------------------------/// 
/// デストラクタ
///-------------------------------------------///
BossEnemy::~BossEnemy() {
	/// ===状態を解放=== ///
	if (currentState_) {
		currentState_->Finalize();
		currentState_.reset();
	}
	/// ==Weapon==== ///
	weapon_.reset();
	/// ===Object3Dの解放=== ///
	object3d_.reset();
}

///-------------------------------------------/// 
/// ゲームシーンで呼び出す初期化処理
///-------------------------------------------///
void BossEnemy::InitGameScene(const Vector3& translate) {

	/// ===BossEnemyの初期化=== ///
	Initialize();

	/// ===位置の設定=== ///
	transform_.translate = translate;

	/// ===Componentの設定=== ///
	SetComponentConfig();

	// 共通の方向光に、Boss追従の補助ポイントライトを加える
	ConfigureCharacterLighting({ 0.0f, 12.0f, -30.0f });

	/// ===BulletManagerの初期化=== ///
	bulletManager_ = std::make_unique<BossBulletManager>();

	// Stateの設定
	ChangeState(std::make_unique<BossMoveState>());
}

///-------------------------------------------/// 
/// 初期化処理
///-------------------------------------------///
void BossEnemy::Initialize() {

	/// ===Object3Dの初期化=== ///
	object3d_ = std::make_unique<Object3d>();
	object3d_->Init(std::make_unique<MiiEngine::Model>(), "CloseEnemy");

	/// ===BaseEnemyの初期化=== ///
	BaseEnemy::Initialize();

	/// ===OBBのサイズを設定=== ///
	SetHalfSize({ 7.0f, 7.5f, 7.0f });
	// 地面との衝突処理のために半サイズYをGroundInfoにセット
	SetHalfSizeY(GetOBB().halfSize.y);

	/// ===Weapon=== ///
	weapon_ = std::make_unique<BossWeapon>();
	weapon_->Initialize();
	weapon_->SetUpParent(this);

	// 無敵時間
	invincibleInfo_.time = 0.5f;

	// HP 
	baseInfo_.HP = maxHP_;

	// 地上戦の放物線弾の予告表示
	groundWarning_ = std::make_unique<Object3d>();
	groundWarning_->Init(std::make_unique<MiiEngine::Model>(), "BossGroundWarning", MiiEngine::LightType::None);
	groundWarning_->SetColor({ 1.0f, 0.12f, 0.04f, 0.38f });
}

///-------------------------------------------/// 
/// 更新処理
///-------------------------------------------///
void BossEnemy::Update() {
	// 死亡している場合は更新しない
	if (baseInfo_.isDead) {
		DeathUpdate();
		return;
	}

	/// ===Timerの更新=== ///
	advanceTimer();
#ifdef USE_IMGUI
	ApplyAttackDebugRequest();
#endif
	// 前半の空中行動はステートが位置を制御する。後半は通常の重力で地上へ戻す。
	baseInfo_.gravity = isGroundBattleActive_ ? -9.8f : 0.0f;

	/// ===Stateの更新=== ///
	if (currentState_) {
		currentState_->Update();
	}

	/// ===BulletManagerの更新=== ///
	bulletManager_->Update(transform_.translate, *player_, *GetGroundOcean(), baseInfo_.deltaTime);

	/// ==Weaponの更新==== ///
	weapon_->Update();

	/// ===Animationの更新=== ///
	UpdateAnimation();
}

///-------------------------------------------/// 
/// 描画
///-------------------------------------------///
void BossEnemy::Draw(MiiEngine::BlendMode mode) {
	if (isGroundWarningVisible_) {
		groundWarning_->Draw(mode);
	}
	if (currentState_) {
		currentState_->Draw(mode);
	}

	/// ==Weaponの描画==== ///
	weapon_->Draw(mode);

	/// ===GameCharacterの描画=== ///
	BaseEnemy::Draw(mode);
}

///-------------------------------------------/// 
/// 地上戦の放物線弾の予告表示
///-------------------------------------------///
void BossEnemy::ShowGroundWarning(const Vector3& position, float radius) {
	if (!groundWarning_) return;
	Vector3 warningPosition = position;
	warningPosition.y = GetGroundYPos() + 0.05f;
	groundWarning_->SetTranslate(warningPosition);
	const float warningRadius = (std::max)(radius, 0.0f);
	groundWarning_->SetScale({ warningRadius, 0.04f, warningRadius });
	isGroundWarningVisible_ = true;
}

///-------------------------------------------/// 
/// 地上戦の放物線弾の予告表示を消す
///-------------------------------------------///
void BossEnemy::HideGroundWarning() {
	isGroundWarningVisible_ = false;
}

///-------------------------------------------/// 
/// ImGui情報の表示
///-------------------------------------------///
void BossEnemy::Information() {
#ifdef USE_IMGUI
	if (ImGui::Begin("ボスエネミー")) {
		ImGui::Text("HP: %u / %u", baseInfo_.HP, maxHP_);
		ImGui::TextUnformatted(IsFirstPhase() ? "空中戦（HP 50% 以上）" : "地上戦（HP 50% 未満）");
		ShowAttackDebug();
		if (ImGui::TreeNode("基本情報")) {
			ShowBasicInformation();
			BossComponent::Information(parameters_);
			ImGui::TreePop();
		}
	}
	ImGui::End();
#endif // USE_IMGUI
}

#ifdef USE_IMGUI
void BossEnemy::ShowBasicInformation() const {
	ShowVector3("位置", transform_.translate);
	const auto& rotation = transform_.rotate;
	ImGui::Text("回転 (Quaternion): (%.2f, %.2f, %.2f, %.2f)", rotation.x, rotation.y, rotation.z, rotation.w);
	ShowVector3("スケール", transform_.scale);
	ImGui::Text("色 (RGBA): (%.2f, %.2f, %.2f, %.2f)", color_.x, color_.y, color_.z, color_.w);
	ShowVector3("OBB 中心", GetOBB().center);
	ShowVector3("OBB 半サイズ", GetOBB().halfSize);
	ImGui::Text("デルタタイム: %.4f 秒", baseInfo_.deltaTime);
	ShowVector3("速度", baseInfo_.velocity);
	ImGui::Text("重力: %.2f", baseInfo_.gravity);
	ImGui::Text("死亡: %s", baseInfo_.isDead ? "はい" : "いいえ");
	ImGui::Text("接地: %s", GetIsGrounded() ? "はい" : "いいえ");
	if (ImGui::TreeNode("ライティング")) {
		ImGui::Text("光沢度: %.2f", baseInfo_.lightInfo_.shininess);
		const auto& light = baseInfo_.lightInfo_.point;
		ImGui::Text("ライトの色 (RGB): (%.2f, %.2f, %.2f)", light.color.x, light.color.y, light.color.z);
		ShowVector3("ライトの位置", light.position);
		ImGui::Text("ライトの強さ: %.2f", light.intensity);
		ImGui::Text("ライトの半径: %.2f", light.radius);
		ImGui::Text("ライトの減衰率: %.2f", light.decay);
		ImGui::TreePop();
	}
}

void BossEnemy::ShowAttackDebug() {
	const bool actualFirstPhase = baseInfo_.HP * 2 >= maxHP_;
	ImGui::BeginDisabled(baseInfo_.isDead || baseInfo_.HP == 0);
	if (ImGui::Checkbox("攻撃を手動で確認", &debugAttackMode_)) {
		debugPhase_ = actualFirstPhase ? 0 : 1;
		debugAttackIndex_ = 0;
		debugRequestedAttack_.reset();
		debugResetRequested_ = true;
	}
	if (debugAttackMode_) {
		const char* phases[] = { "空中戦（HP 50% 以上）", "地上戦（HP 50% 未満）" };
		if (ImGui::Combo("確認するフェーズ", &debugPhase_, phases, IM_ARRAYSIZE(phases))) {
			debugAttackIndex_ = 0;
			debugRequestedAttack_.reset();
			debugResetRequested_ = true;
		}
		const std::span<const DebugAttack> attacks = IsFirstPhase()
			? std::span<const DebugAttack>(kAirAttacks) : std::span<const DebugAttack>(kGroundAttacks);
		if (ImGui::BeginCombo("攻撃", attacks[debugAttackIndex_].name)) {
			for (int i = 0; i < static_cast<int>(attacks.size()); ++i) {
				const bool selected = debugAttackIndex_ == i;
				if (ImGui::Selectable(attacks[i].name, selected)) {
					debugAttackIndex_ = i;
				}
				if (selected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		const auto& attack = attacks[debugAttackIndex_];
		if (ImGui::Button("この攻撃を再生")) {
			debugRequestedAttack_ = attack.createState();
			debugResetRequested_ = true;
		}
		ImGui::TextDisabled("手動再生は射程とクールダウンを無視します。");
		if (ImGui::TreeNodeEx("攻撃パラメーター", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::PushID(static_cast<int>(attack.attack));
			BossComponent::EditAttackParameters(attack.attack, parameters_);
			ImGui::PopID();
			ImGui::TreePop();
		}
	}
	ImGui::EndDisabled();

	// 調整値は明示的に保存したときだけファイルに書き込む。
	if (ImGui::Button("Jsonから再読み込み")) {
		SetComponentConfig();
	}
	ImGui::SameLine();
	if (ImGui::Button("Jsonへ保存")) {
		BossComponent::SaveToJson(kParameterFilePath_, parameters_);
	}
}

void BossEnemy::ApplyAttackDebugRequest() {
	if (!debugResetRequested_) {
		return;
	}
	debugResetRequested_ = false;
	isGroundBattleActive_ = !IsFirstPhase();
	ChangeState(std::make_unique<BossMoveState>());
	bulletManager_->ClearProjectiles();

	if (debugAttackMode_) {
		// 空中戦と地上戦で、それぞれの高さから再生する。
		transform_.translate.y = GetGroundYPos() + GetOBB().halfSize.y;
		if (IsFirstPhase()) {
			transform_.translate.y += BossMoveState::kHoverHeight;
		}
		Vector3 direction = player_->GetTransform().translate - transform_.translate;
		direction.y = 0.0f;
		if (Length(direction) > 0.001f) {
			SetRotate(Math::DirectionToQuaternion({ 0.0f, 0.0f, 1.0f }, Normalize(direction)));
		}
	}
	if (debugRequestedAttack_) {
		ChangeState(std::move(debugRequestedAttack_));
	}
}
#endif // USE_IMGUI

///-------------------------------------------/// 
/// 衝突処理
///-------------------------------------------///
void BossEnemy::OnCollision(MiiEngine::Collider* collider) {
	/// ===GameCharacterの衝突=== ///
	BaseEnemy::OnCollision(collider);

#ifdef USE_IMGUI
	if (debugAttackMode_) {
		return;
	}
#endif
	/// ===Playerとの衝突=== ///
	// Weaponとの当たり判定
	if (collider->GetColliderName() == MiiEngine::ColliderName::PlayerWeapon) {
		// クールタイム中でなければノックバック処理を実行
		if (!invincibleInfo_.isInvincible) {
			// 通常攻撃の時
			if (player_->GetActiveAttackFlag()) {
				
				// ノックバック方向の計算
				Vector3 toWeapon = collider->GetTransform().translate - transform_.translate;
				toWeapon.y = 0.0f; // Y軸は無視
				toWeapon = -Normalize(toWeapon); // 反転して正規化
				// StateをHitReactionStateに変更
				ChangeState(std::make_unique<BossHitReactionState>(toWeapon));

				// HPを減少
				baseInfo_.HP--;
				hitParticle_ = Service::Particle::Emit("EnemyHitEffect", transform_.translate);

				// 無敵時間のセット
				SetInvincibleTime();
			}
		}
	}
}

///-------------------------------------------/// 
/// 状態の変更
///-------------------------------------------///
void BossEnemy::ChangeState(std::unique_ptr<BossState> nextState) {
	if (currentState_) {
		// 古い状態を解放
		currentState_->Finalize();
		currentState_.reset();
	}

	// 新しい状態をセット
	currentState_ = std::move(nextState);
	// 新しい状態を初期化
	currentState_->Enter(this);
}

///-------------------------------------------/// 
/// パラメータの設定
///-------------------------------------------///
void BossEnemy::SetComponentConfig() {
	// Jsonファイルからパラメータを読み込む
	BossComponent::LoadFromJson(kParameterFilePath_, parameters_);

	// jumpSmashAttackの距離は攻撃射程と連動させる
	parameters_.jumpSmashAttack.minDistance = parameters_.attackRange.jumpSmashMin;
	parameters_.jumpSmashAttack.maxDistance = parameters_.attackRange.jumpSmashMax;
}

///-------------------------------------------/// 
/// 時間を進める
///-------------------------------------------///
void BossEnemy::advanceTimer() {

	// 死んでなければ
	if (!baseInfo_.isDead) {
		// 無敵タイマーを進める
		if (invincibleInfo_.timer > 0.0f) {
			invincibleInfo_.timer -= baseInfo_.deltaTime;
			invincibleInfo_.isInvincible = true;
		} else {
			invincibleInfo_.isInvincible = false;
			invincibleInfo_.timer = 0.0f;
		}
	}

	// 攻撃のクールダウンを進める
	cooldownTimer_.rotateAttack= (std::max)(0.0f, cooldownTimer_.rotateAttack - GetDeltaTime());
	cooldownTimer_.downwardSwingAttack = (std::max)(0.0f, cooldownTimer_.downwardSwingAttack - GetDeltaTime());
	cooldownTimer_.jumpSmashAttack = (std::max)(0.0f, cooldownTimer_.jumpSmashAttack - GetDeltaTime());
	cooldownTimer_.diveAttack = (std::max)(0.0f, cooldownTimer_.diveAttack - GetDeltaTime());
	cooldownTimer_.dangerAreaAttack = (std::max)(0.0f, cooldownTimer_.dangerAreaAttack - GetDeltaTime());
	cooldownTimer_.missileAttack = (std::max)(0.0f, cooldownTimer_.missileAttack - GetDeltaTime());
	cooldownTimer_.orbitingOrbs = (std::max)(0.0f, cooldownTimer_.orbitingOrbs - GetDeltaTime());
	cooldownTimer_.parabolicShot = (std::max)(0.0f, cooldownTimer_.parabolicShot - GetDeltaTime());
}

///-------------------------------------------/// 
///	死亡時の処理
///-------------------------------------------///
void BossEnemy::DeathUpdate() {

	if (!isTentativeDeath_) {
		if (currentState_) {
			currentState_->Finalize();
			currentState_.reset();
		}
		HideGroundWarning();
		bulletManager_->ClearMissiles();
		// ヒットパーティクルを止める
		if (hitParticle_) {
			hitParticle_->Stop();
			hitParticle_ = nullptr;
		}
		// パーティクルの発生
		deathParticle_ = Service::Particle::Emit("EnemyDeathParticle", transform_.translate);

		// フラグを立てる
		isTentativeDeath_ = true;
		
		// 速度を0にする
		baseInfo_.velocity = {0.0f, 0.0f, 0.0f};
		// 透明度を下げる
		color_ = { 1.0f, 1.0f, 1.0f, 0.0f };
		// コライダーを消す
		SetColliderActive(false);
	}
}
