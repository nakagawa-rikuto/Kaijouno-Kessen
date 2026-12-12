#pragma once
///===Include===///
// 関連ヘッダー
#include "Base/PlayerState.h"
// C++
#include <array>
#include <string>

/// ===前方宣言=== ///
class PlayerWeapon;

///=====================================================///
/// AttackState
///=====================================================///
class AttackState : public PlayerState {
public:
	enum class Type { Melee, Beam };

public:
	/// <summary>
	/// 攻撃種別とコンボ・踏み込みの初期値を設定する。
	/// </summary>
	explicit AttackState(Type type = Type::Melee);

	/// <summary>
	/// 攻撃ステートを破棄する。
	/// </summary>
	~AttackState() override = default;

	/// <summary>
	/// ビームの発射または近接コンボの初段を開始する。
	/// </summary>
	/// <param name="player">状態に入る対象のプレイヤーを指すポインタ。</param>
	/// <param name="camera">状態で使用するゲームカメラを指すポインタ。</param>
	void Enter(Player* player, MiiEngine::CameraCommon* camera) override;

	/// <summary>
	/// ビーム発射後の硬直、または近接攻撃の進行とコンボ受付を更新する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 攻撃フラグと武器の判定を解除し、ステートを終了する。
	/// </summary>
	void Finalize() override;

public: ///===Getter===///
	// ステートで実行する攻撃種別を返す。
	Type GetType() const { return type_; }

private: ///===メンバ変数===///
	// 攻撃中の移動に適用する減速率
	static constexpr float kAttackDeceleration = 0.4f;

	Type type_;
	float beamRecoveryRemaining_ = 0.0f;

	// 攻撃アニメーションの名前
	std::array<const char*, 3> attackAnimationNames_;

	// 入力を受け付ける進捗
	float comboAcceptNormalizeTime_ = 0.8f;

	// アニメーション終了後のコンボ受付時間
	float comboAcceptExtraTime_ = 0.2f;

	// 現在の攻撃
	int attackIndex_ = 0;

	// 攻撃中フラグ
	bool isAttacking_ = false;

	// コンボ可能フラグ
	bool canCombo_ = false;
	// 次の攻撃の入力を受け付けたか
	bool comboQueued_ = false;

	//アニメーション終了後のコンボ受付タイマー
	float comboAcceptTimer_ = 0.0f;

	// 攻撃開始時の前方移動の強さ
	float moveForwardStrength_ = 0.5f;

	// マウスの方向を向くサイの補間速度
	float rotationLerpSpeed_ = 55.0f;

private: ///===メンバ関数===///
	/// <summary>
	/// 指定段の近接攻撃アニメーションと武器の追従を開始する。
	/// </summary>
	/// <param name="attackIndex">開始する攻撃のIndex</param>
	void StartAttack(int attackIndex);

	/// <summary>
	/// コンボの予約と武器の攻撃状態をリセットする。
	/// </summary>
	void CancelAttack();

	/// <summary>
	/// 攻撃開始時に正面方向へ踏み込み、水面に波紋を出す。
	/// </summary>
	void moveForwardOnAttackStart();

	/// <summary>
	/// マウスレイと水平面の交点を求め、プレイヤーをその方向へ回転させる。
	/// </summary>
	void FaceMouseDirection();
};
