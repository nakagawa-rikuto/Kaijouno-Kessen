#pragma once
/// ===Include=== ///
// GameCharacter
#include "application/Game/Entity/GameCharacter/GameCharacter.h"
// Component
#include "Component/PlayerComponent.h"
// State
#include "State/Base/PlayerState.h"
// Weapon
#include "Weapon/PlayerWeapon.h"
// C++
#include <optional>
#include <unordered_map>

/// ===前方宣言=== ///
class Enemy;
class MovementArea;
namespace MiiEngine {
	class FollowCamera;
}

///=====================================================///
/// Player
///=====================================================///
class Player : public GameCharacter<MiiEngine::OBBCollider> {
public:
	/// <summary>
	/// プレイヤーの各種状態を初期化前の値にする。
	/// </summary>
	Player() = default;

	/// <summary>
	/// 現在のステートと武器を終了し、コライダーとモデルを解放する。
	/// </summary>
	~Player();

	/// <summary>
	/// プレイヤーを指定位置に配置し、カメラ・武器・初期ステートを設定する。
	/// </summary>
	/// <param name="translate">初期位置を表すベクトル。</param>
	void InitGame(const Vector3& translate, MiiEngine::FollowCamera* camera);

	/// <summary>
	/// プレイヤーのモデルとコライダーを初期化し、近接攻撃データを読み込む。
	/// </summary>
	void Initialize() override;

	/// <summary>
	/// 入力やタイマーを更新し、プレイヤーの状態に応じた行動を実行する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// キャラクター共通の更新と移動後の水しぶき・攻撃処理を実行する。
	/// </summary>
	void UpdateAnimation();

	/// <summary>
	/// クリア演出で設定された姿勢をモデルの描画へ反映する。
	/// </summary>
	void UpdateClearPose();

	/// <summary>
	/// プレイヤーのモデルと武器を描画する。
	/// </summary>
	/// <param name="mode"></param>
	void Draw(MiiEngine::BlendMode mode = MiiEngine::BlendMode::KBlendModeNormal) override;

	/// <summary>
	/// プレイヤーのライト情報と調整項目を ImGui に表示する。
	/// </summary>
	void Information() override;

public: /// ===衝突判定=== ///
	/// <summary>
	/// 共通の衝突処理を実行し、敵の武器や弾による被弾を処理する。
	/// </summary>
	/// <param name="collider">衝突した相手の Collider へのポインター。</param>
	void OnCollision(MiiEngine::Collider* collider) override;
	/// 通常の無敵時間を適用して、まとめたダメージ量を一度に受ける。

	/// <summary>
	/// 無敵状態などを確認し、HP 減少・ノックバック・被弾演出を適用する。
	/// </summary>
	bool ReceiveDamage(uint32_t amount, const Vector3& sourcePosition);

public: /// ===Animation=== ///
	/// <summary>
	/// 指定した名前のアニメーションをループ設定付きで再生する。
	/// </summary>
	void PlayAnimation(const std::string& animationName, bool isLoop);

	/// <summary>
	/// 現在再生しているアニメーションが終了したかを返す。
	/// </summary>
	bool IsAnimationFinished() const;

	/// <summary>
	/// 現在のアニメーションの正規化された進行率を返す。
	/// </summary>
	float GetAnimationNormalizeTime() const;

public: /// ===Getter=== ///
	/// <summary>
	/// プレイヤーが持つ武器へのポインターを返す。
	/// </summary>
	PlayerWeapon* GetWeapon() const { return weapon_.get(); };

	/// <summary>
	/// プレイヤーの行動パラメータへの読み取り専用参照を返す。
	/// </summary>
	const PlayerComponent::Parameters& GetParameters() const { return parameters_; }

	/// <summary>
	/// フレームで取得した左スティック入力を返す。
	/// </summary>
	const Vector2& GetLeftStickValue() const { return leftStickValue_; }

	/// <summary>
	/// フレームで取得した右スティック入力を返す。
	/// </summary>
	const Vector2& GetRightStickValue() const { return rightStickValue_; }

	/// <summary>
	/// フレームで取得したキーボードの移動入力を返す。
	/// </summary>
	const Vector2& GetKeybordValue() const { return keybordValue_; }

	/// <summary>
	/// フレームで取得したマウスの移動量を返す。
	/// </summary>
	const Vector2& GetMouseValue() const { return mouseValue_; }

	/// <summary>
	/// 指定 ID の攻撃データを探し、登録がなければ nullptr を返す。
	/// </summary>
	const AttackData* GetAttackData(int attackID) const;

	/// <summary>
	/// 回避のクールダウンが終了したかを返す。
	/// </summary>
	bool CanDodge() const { return coolDownInfo_.timer <= 0.0f; }

	/// <summary>
	/// 攻撃が有効な状態かを返す。
	/// </summary>
	bool GetActiveAttackFlag() const { return activeInfo_.isAttacking; }

	/// <summary>
	/// 回避が有効な状態かを返す。
	/// </summary>
	bool GetActiveDodgeFlag() const { return activeInfo_.isDodge; }

	/// <summary>
	/// 現在の攻撃が近接攻撃かを返す。
	/// </summary>
	bool IsMeleeAttacking() const;

	/// <summary>
	/// ビームの発射に向けてチャージ中かを返す。
	/// </summary>
	bool IsChargingBeam() const { return isChargingBeam_; }

	/// <summary>
	/// 現在選択している攻撃が遠距離攻撃かを返す。
	/// </summary>
	bool IsRangedAttackSelected() const { return isRangedAttackSelected_; }

	/// <summary>
	/// ビームのチャージ時間を進行率として返す。
	/// </summary>
	float GetBeamChargeRatio() const;

public: /// ===Setter=== ///
	/// <summary>
	/// 追従カメラの対象をプレイヤーの位置と回転に設定する。
	/// </summary>
	void SetCameraTargetPlayer();

	/// <summary>
	/// 移動可能なエリアを設定し、現在位置を範囲内に収める。
	/// </summary>
	void SetMovementArea(const MovementArea& area);

	/// <summary>
	/// プレイヤーのワールド位置を設定して移動範囲内に収める。
	/// </summary>
	void SetTranslate(const Vector3& translate) override;

	/// <summary>
	/// 指定時間の無敵状態を開始する。
	/// </summary>
	void SetInvincibleTime(const float& time);

	/// <summary>
	/// プレイヤーに掛かる重力加速度を設定する。
	/// </summary>
	void SetGravity(const float& gravity) { baseInfo_.gravity = gravity; };

	/// <summary>
	/// 回避のクールダウンを設定値から開始する。
	/// </summary>
	void SetDodgeCoolDown() { coolDownInfo_.timer = parameters_.dodge.coolTime; }

	/// <summary>
	/// 攻撃の有効フラグを設定する。
	/// </summary>
	void SetActiveAttackFlag(bool isActive) { activeInfo_.isAttacking = isActive; }

	/// <summary>
	/// 回避の有効フラグを設定する。
	/// </summary>
	void SetActiveDodgeFlag(bool isDodge) { activeInfo_.isDodge = isDodge; }

public: /// ===State用関数=== ///
	/// <summary>
	/// 現在のステートを終了し、次のステートを開始する。
	/// </summary>
	/// <param name="newState">新しい状態を表す std::unique_ptr<PlayerState>。この引数は呼び出し側からムーブされ、所有権は関数に移ります。</param>
	void ChangState(std::unique_ptr<PlayerState> newState);

	/// <summary>
	/// 攻撃入力に応じて近接攻撃またはビームのチャージと発射を処理する。
	/// </summary>
	bool TryStartAttack();

	/// <summary>
	/// 近接攻撃が選択されているときの攻撃入力を確認する。
	/// </summary>
	bool IsMeleeAttackTriggered() const;

	/// <summary>
	/// チャージ時間とチャージ中のフラグをリセットする。
	/// </summary>
	void ResetBeamCharge();

	/// <summary>
	/// ビームの発射位置を記録して発射イベントを予約する。
	/// </summary>
	void QueueBeamShot();

	/// <summary>
	/// 予約されたビームの発射位置を取り出し、予約を解除する。
	/// </summary>
	std::optional<Vector3> ConsumeBeamShot();

private: /// ===変数の宣言=== ///
	// カメラ
	MiiEngine::FollowCamera* camera_ = nullptr;

	/// ===Weapon=== ///
	std::unique_ptr<PlayerWeapon> weapon_;

	/// ===Component=== ///
	PlayerComponent::Parameters parameters_{};

	/// ===State=== ///
	std::unique_ptr<PlayerState> currentState_;

	/// ===攻撃データ=== ///
	std::unordered_map<int, AttackData> attackDataMap_;
	bool isRangedAttackSelected_ = false;
	bool isChargingBeam_ = false;
	float beamChargeTime_ = 0.0f;
	std::optional<Vector3> beamShotOrigin_;

	/// ===入力情報=== ///
	Vector2 leftStickValue_;  // 左スティックの入力値
	Vector2 rightStickValue_; // 右スティックの入力値
	Vector2 keybordValue_;    // キーボードの入力値
	Vector2 mouseValue_;      // マウスの入力値

	/// ===無敵時間の情報=== ///
	struct InvincibleInfo {
		float time = 1.0f;   // 無敵時間
		float timer = 0.0f;  // 無敵タイマー
		bool isFlag = false; // 無敵フラグ
	};
	InvincibleInfo invincibleInfo_;

	/// ===アクティブ情報=== ///
	struct ActiveInfo {
		bool isAttacking = false; // 攻撃中フラグ
		bool isDodge = false;     // 回避中フラグ
	};
	ActiveInfo activeInfo_;

	/// ===クールダウン情報=== ///
	struct CoolDownInfo {
		float timer = 0.0f;      // 回避タイマー
	};
	CoolDownInfo coolDownInfo_;

	// 移動範囲の制約
	const MovementArea* movementArea_ = nullptr;

private:
	/// <summary>
	/// 移動・回避・被弾と無敵時間、HP の初期値を設定する。
	/// </summary>
	void SettingParamita();

	/// <summary>
	/// 攻撃データを JSON から読み込み、指定 ID で登録する。
	/// </summary>
	/// <param name="attackID">攻撃データのID。</param>
	/// <param name="filePath">JSONファイルのパス。</param>
	void LoadAttackData(int attackID, const std::string& filePath);

	/// <summary>
	/// 無敵時間と回避のクールダウンを進める。
	/// </summary>
	void advanceTimer();

	/// <summary>
	/// 移動範囲が設定されていれば現在位置を範囲内に収める。
	/// </summary>
	void ConstrainPosition();
};
