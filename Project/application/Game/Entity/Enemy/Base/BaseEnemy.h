#pragma once
/// ===Include=== ///
// GameCharacter
#include "application/Game/Entity/GameCharacter/GameCharacter.h"
// c++
#include <random>

/// ===前方宣言=== ///
namespace MiiEngine {
	class ParticleGroup;
}
class Player;

///=====================================================///
/// Enemy
///=====================================================///
class BaseEnemy : public GameCharacter<MiiEngine::OBBCollider> {
public:
	/// <summary>
	/// 敵の共通データを初期状態にする。
	/// </summary>
	BaseEnemy() = default;

	/// <summary>
	/// コライダーの登録を解除し、描画オブジェクトを解放する。
	/// </summary>
	virtual ~BaseEnemy();

	/// <summary>
	/// 派生クラスでゲームシーンに敵を配置する。
	/// </summary>
	/// <param name="translate">シーンの位置を指定する平行移動ベクトル。const参照で渡される。</param>
	virtual void InitGameScene(const Vector3& translate) = 0;

	/// <summary>
	/// カメラを取得し、敵のコライダーを初期化して登録する。
	/// </summary>
	void Initialize() override;

	/// <summary>
	/// 派生クラスで敵の状態をフレームごとに更新する。
	/// </summary>
	virtual void Update() override = 0;

	/// <summary>
	/// 共通のキャラクター更新を呼び出し、モデルやアニメーションに反映する。
	/// </summary>
	void UpdateAnimation();

	/// <summary>
	/// キャラクター共通の描画処理で敵を描画する。
	/// </summary>
	/// <param name="mode">描画に使用するブレンドモード。既定値は BlendMode::KBlendModeNormal。</param>
	virtual void Draw(MiiEngine::BlendMode mode = MiiEngine::BlendMode::KBlendModeNormal) override;

	/// <summary>
	/// 派生クラスで敵のデバッグ情報を表示する。
	/// </summary>
	virtual void Information() override = 0;

	/// <summary>
	/// 指定方向の水平成分を向くように回転を補間する。
	/// </summary>
	/// <param name="direction">回転目標の方向</param>
	/// <param name="lerpT">回転完了までの時間</param>
	void UpdateRotationTowards(const Vector3& direction, float lerpT);

public: /// ===衝突判定=== ///
	/// <summary>
	/// 衝突フラグを立て、キャラクター共通の衝突処理を実行する。
	/// </summary>
	/// <param name="collider">衝突した相手を表す Collider へのポインター。</param>
	virtual void OnCollision(MiiEngine::Collider* collider) override;

public: /// ===Getter=== ///
	/// <summary>
	/// 追跡対象のプレイヤーを返す。
	/// </summary>
	Player* GetPlayer() const { return player_; };

	/// <summary>
	/// 目標方向への回転が完了しているかを返す。
	/// </summary>
	bool GetIsRotationComplete() const { return isRotationComplete_; };

	/// <summary>
	/// 死亡時の初回処理が済んだかを返す。
	/// </summary>
	bool GetIsTentativeDeath() const { return isTentativeDeath_; };

public: /// ===Setter=== ///
	/// <summary>
	/// 追跡対象のプレイヤーを設定する。
	/// </summary>
	void SetPlayer(Player* player) { player_ = player; };

	/// <summary>
	/// 目標方向への回転の完了状態を設定する。
	/// </summary>
	void SetIsRotationComplete(bool flag) { isRotationComplete_ = flag; };

	/// <summary>
	/// 死亡時の初回処理の完了状態を設定する。
	/// </summary>
	void SetIsTentativeDeath(bool flag) { isTentativeDeath_ = flag; };

	/// <summary>
	/// 無敵タイマーを設定し、無敵状態を開始する。
	/// </summary>
	void SetInvincibleTime();

	/// <summary>
	/// コライダーを衝突判定に登録または登録解除する。
	/// </summary>
	void SetColliderActive(bool isActive);

protected: /// ===変数の宣言=== ///
	MiiEngine::CameraCommon* camera_ = nullptr; // カメラ
	Player* player_ = nullptr; // Player

	bool isTentativeDeath_ = false; // 仮死亡フラグ

	/// ===無敵時間情報=== ///
	struct InvincibleInfo {
		float time = 0.5f;			// 無敵時間
		float timer = 0.0f;			// 無敵タイマー
		bool isInvincible = false;	// 無敵フラグ
	};
	InvincibleInfo invincibleInfo_; // 無敵時間情報

private:
	// 回転完了フラグ
	bool isRotationComplete_ = false;
};
