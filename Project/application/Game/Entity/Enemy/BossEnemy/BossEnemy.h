#pragma once
/// ===Include=== ///
// BaseEnemy
#include "application/Game/Entity/Enemy/Base/BaseEnemy.h"
// Weapon
#include "Weapon/BossWeapon.h"
// State
#include "State/Base/BossState.h"
// Component
#include "Component/BossComponent.h"
// BulletManager
#include "Bullet/BossBulletManager.h"
// C++
#include <string>

///=====================================================///
/// BossEnemy
///=====================================================///
class BossEnemy : public BaseEnemy {
public:
	/// <summary>
	/// ボスの戦闘データを初期状態にする。
	/// </summary>
	BossEnemy() = default;

	/// <summary>
	/// 現在の行動を終了し、武器と描画オブジェクトを解放する。
	/// </summary>
	~BossEnemy();

	/// <summary>
	/// ボスを指定位置に配置し、戦闘の設定と初期ステートを用意する。
	/// </summary>
	/// <param name="translate">シーンの位置を指定する平行移動ベクトル。const参照で渡される。</param>
	virtual void InitGameScene(const Vector3& translate);

	/// <summary>
	/// モデルと当たり判定・武器を初期化し、最大 HP を設定する。
	/// </summary>
	virtual void Initialize() override;

	/// <summary>
	/// 生死と戦闘フェーズを確認し、行動・弾・武器・モデルを更新する。
	/// </summary>
	virtual void Update() override;

	/// <summary>
	/// 現在のステートと武器、ボスのモデルを描画する。
	/// </summary>
	/// <param name="mode">描画に使用するブレンドモード。既定値は BlendMode::KBlendModeNormal。</param>
	virtual void Draw(MiiEngine::BlendMode mode = MiiEngine::BlendMode::KBlendModeNormal) override;

	/// <summary>
	/// ボスの戦闘状態や調整項目を ImGui に表示する。
	/// </summary>
	virtual void Information() override;

public: /// ===衝突判定=== ///
	/// <summary>
	/// 共通の衝突処理を実行し、プレイヤーの武器が命中したらダメージを受ける。
	/// </summary>
	/// <param name="collider">衝突した相手を表す Collider へのポインター。</param>
	void OnCollision(Collider* collider) override;

	/// <summary>
	/// ダメージの可否を判定し、HP・被弾演出・無敵時間に反映する。
	/// </summary>
	void ReceiveDamage(uint32_t amount, const Vector3& sourcePosition);

public: /// ===その他関数=== ///
	/// <summary>
	/// 現在の行動を終了し、次のステートに切り替える。
	/// </summary>
	/// <param name="nextState">次の敵の状態を表すユニークポインタ。</param>
	void ChangeState(std::unique_ptr<BossState> nextState);

	/// ===攻撃判定=== ///

	/// <summary>
	/// 射程とクールダウンから回転攻撃が可能か判定する。
	/// </summary>
	bool CanRotateAttack(float distToPlayer) const {return distToPlayer <= parameters_.attackRange.rotateAttack && cooldownTimer_.rotateAttack <= 0.0f; }

	/// <summary>
	/// 射程とクールダウンから振り下ろし攻撃が可能か判定する。
	/// </summary>
	bool CanDownSwingAttack(float distToPlayer) const {return distToPlayer <= parameters_.attackRange.downwardSwingAttack && cooldownTimer_.downwardSwingAttack <= 0.0f; }

	/// <summary>
	/// 最小・最大射程とクールダウンからジャンプ叩きつけが可能か判定する。
	/// </summary>
	bool CanJumpSmashAttack(float distToPlayer) const {return parameters_.attackRange.jumpSmashMin <= distToPlayer && distToPlayer <= parameters_.attackRange.jumpSmashMax && cooldownTimer_.jumpSmashAttack <= 0.0f; }

	/// <summary>
	/// 射程とクールダウンからダイブ攻撃が可能か判定する。
	/// </summary>
	bool CanDiveAttack(float distToPlayer) const { return distToPlayer <= parameters_.attackRange.diveAttack && cooldownTimer_.diveAttack <= 0.0f; }

	/// <summary>
	/// 弾数・射程・クールダウンからミサイル攻撃が可能か判定する。
	/// </summary>
	bool CanMissileAttack(float distToPlayer) const { return parameters_.missileAttack.bulletCount > 0 && distToPlayer <= parameters_.attackRange.missileAttack && cooldownTimer_.missileAttack <= 0.0f; }

	/// <summary>
	/// 射程とクールダウンから周回弾攻撃が可能か判定する。
	/// </summary>
	bool CanOrbitingOrbs(float distToPlayer) const {return distToPlayer <= parameters_.attackRange.orbitingOrbs && cooldownTimer_.orbitingOrbs <= 0.0f; }

	/// <summary>
	/// 射程とクールダウンから放物線攻撃が可能か判定する。
	/// </summary>
	bool CanParabolicShot(float distToPlayer) const {return distToPlayer <= parameters_.attackRange.parabolicShot && cooldownTimer_.parabolicShot <= 0.0f; }

public: /// ===Getter=== ///
	/// <summary>
	/// ボスの武器への参照を返す。
	/// </summary>
	BossWeapon& GetWeapon() const { return *weapon_; }

	/// <summary>
	/// ボスの弾を管理するオブジェクトへの参照を返す。
	/// </summary>
	BossBulletManager& GetBulletManager() const { return *bulletManager_; }

	/// <summary>
	/// ボスの行動パラメータへの読み取り専用参照を返す。
	/// </summary>
	const BossComponent::Parameters& GetComponentParameters() const { return parameters_; }

	/// <summary>
	/// 通常戦闘または手動確認で、空中戦側の行動を使うかを返す。
	/// </summary>
	bool IsFirstPhase() const {
#ifdef USE_IMGUI
		if (debugAttackMode_) {
			return debugPhase_ == 0;
		}
#endif
		return battlePhase_ != BattlePhase::Ground;
	}
#ifdef USE_IMGUI
	/// <summary>
	/// 攻撃の手動確認モードが有効かを返す。
	/// </summary>
	bool IsDebugAttackMode() const { return debugAttackMode_; }
#endif

	/// <summary>
	/// ボスの最大 HP を返す。
	/// </summary>
	uint32_t GetMaxHP() const { return maxHP_; }

	/// <summary>
	/// 戦闘フェーズを地上戦に切り替える。
	/// </summary>
	void BeginGroundBattle();

public: /// ===Setter=== ///
	/// <summary>
	/// 回転攻撃のクールダウンを開始する。
	/// </summary>
	void SetRotateAttackCooldown() { cooldownTimer_.rotateAttack = parameters_.attackCooldown.rotateAttack; }

	/// <summary>
	/// 振り下ろし攻撃のクールダウンを開始する。
	/// </summary>
	void SetDownwardSwingAttackCooldown() { cooldownTimer_.downwardSwingAttack = parameters_.attackCooldown.downwardSwingAttack; }

	/// <summary>
	/// ジャンプ叩きつけのクールダウンを開始する。
	/// </summary>
	void SetJumpSmashAttackCooldown() { cooldownTimer_.jumpSmashAttack = parameters_.attackCooldown.jumpSmashAttack; }

	/// <summary>
	/// ダイブ攻撃のクールダウンを開始する。
	/// </summary>
	void SetDiveAttackCooldown() { cooldownTimer_.diveAttack = parameters_.attackCooldown.diveAttack; }

	/// <summary>
	/// ミサイル攻撃のクールダウンを開始する。
	/// </summary>
	void SetMissileAttackCooldown() { cooldownTimer_.missileAttack = parameters_.attackCooldown.missileAttack; }

	/// <summary>
	/// 周回弾攻撃のクールダウンを開始する。
	/// </summary>
	void SetOrbitingOrbsCooldown() { cooldownTimer_.orbitingOrbs = parameters_.attackCooldown.orbitingOrbs; }

	/// <summary>
	/// 放物線攻撃のクールダウンを開始する。
	/// </summary>
	void SetParabolicShotCooldown() { cooldownTimer_.parabolicShot = parameters_.attackCooldown.parabolicShot; }

private:
	/// ===Weapon=== ///
	std::unique_ptr<BossWeapon> weapon_; // 武器

	/// ===State=== ///
	std::unique_ptr<BossState> currentState_; // 現在のState

	/// ===Component=== ///
	BossComponent::Parameters parameters_; // パラメータ
	const std::string kParameterFilePath_ = "Resource/Json/Component/Bossparameters.json"; // パラメータファイルパス

	/// ===BulletManager=== ///
	std::unique_ptr<BossBulletManager> bulletManager_;

	/// ===Particle=== ///
	MiiEngine::ParticleGroup* hitParticle_ = nullptr;
	MiiEngine::ParticleGroup* deathParticle_ = nullptr;

	/// ===クールダウン=== ///
	BossComponent::AttackCooldown cooldownTimer_;
	enum class BattlePhase { Air, Transition, Ground };
	BattlePhase battlePhase_ = BattlePhase::Air;
	static constexpr uint32_t maxHP_ = 120;

#ifdef USE_IMGUI
	bool debugAttackMode_ = false;
	int debugPhase_ = 0;
	int debugAttackIndex_ = 0;
	bool debugResetRequested_ = false;
	std::unique_ptr<BossState> debugRequestedAttack_;
#endif

private:
#ifdef USE_IMGUI
	/// <summary>
	/// 変換・当たり判定・移動・ライトの値を表示する。
	/// </summary>
	void ShowBasicInformation() const;

	/// <summary>
	/// 手動で再生する攻撃の選択とパラメータ編集の UI を表示する。
	/// </summary>
	void ShowAttackDebug();

	/// <summary>
	/// 予約された手動確認に備えて戦闘状態を戻し、指定された攻撃を開始する。
	/// </summary>
	void ApplyAttackDebugRequest();
#endif

	/// <summary>
	/// JSON から戦闘パラメータを読み込み、ジャンプ攻撃の移動距離に射程を反映する。
	/// </summary>
	void SetComponentConfig();

	/// <summary>
	/// 無敵時間と各攻撃のクールダウンを更新する。
	/// </summary>
	void advanceTimer();

	/// <summary>
	/// 行動・弾・被弾演出を片付け、死亡演出と当たり判定の解除を一度だけ行う。
	/// </summary>
	void DeathUpdate();
};
