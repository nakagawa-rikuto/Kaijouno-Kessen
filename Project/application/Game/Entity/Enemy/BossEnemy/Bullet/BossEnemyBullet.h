#pragma once
///===Include===///
// エンジン
#include <Engine/Collider/SphereCollider.h>

/// ===前方宣言=== ///
namespace MiiEngine {
	class ParticleGroup;
}

///=====================================================///
/// BossEnemyBullet
/// ボスの弾
///=====================================================///
class BossEnemyBullet : public MiiEngine::SphereCollider {
public:
	/// <summary>
	/// ボスの弾のデータを初期状態にする。
	/// </summary>
	BossEnemyBullet() = default;

	/// <summary>
	/// モデルを解放し、コライダーと軌跡パーティクルを解除する。
	/// </summary>
	~BossEnemyBullet();

	/// <summary>
	/// 接触判定を有効にした状態で弾を初期化する。
	/// </summary>
	void Initialize() override;

	/// <summary>
	/// 弾のモデルと球形コライダーを初期化し、指定に応じて接触判定に登録する。
	/// </summary>
	void Initialize(bool enableContactCollision);

	/// <summary>
	/// 生存中の弾の残り時間と位置を更新する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 弾の位置を設定し、軌跡とコライダーを追従させる。
	/// </summary>
	void UpdatePosition(const Vector3& position);

	/// <summary>
	/// 描画インターフェース用の空実装。
	/// </summary>
	/// <param name="mode">ブレンドモード</param>
	void Draw(MiiEngine::BlendMode mode) override;

	/// <summary>
	/// デバッグ表示インターフェース用の空実装。
	/// </summary>
	void Information() override;

	/// <summary>
	/// 弾の初期位置と寿命を設定し、軌跡パーティクルを再生する。
	/// </summary>
	/// <param name="translate">生成位置</param>
	/// <param name="lifeTime">生存時間</param>
	void Create(const Vector3& translate, float lifeTime);

	/// <summary>
	/// 衝突通知を受け取るインターフェース用の空実装。
	/// </summary>
	/// <param name="collider">コライダー</param>
	void OnCollision(Collider* collider) override;

public: ///===Getter===///
	// 弾の寿命が残っているかを返す。
	bool IsAlive() const { return info_.isAlive; }

private: ///===メンバ変数===///
	// 弾の衝突判定に使う球の半径
	static constexpr float kCollisionRadius = 2.0f;

	/// ===基本情報=== ///
	struct BaseInfo {
		float lifeTime = 3.0f; // 生存時間
		bool isAlive = false; // 生存フラグ
	};
	BaseInfo info_;

	// ParticleGroup
	MiiEngine::ParticleGroup* bulletParticle_ = nullptr;

	// 生存タイマー
	float lifeTimer_ = 0.0f;

private: ///===メンバ関数===///
	/// <summary>
	/// 寿命タイマーを減らし、時間切れの弾を非生存状態にする。
	/// </summary>
	void PromoteTimer();
};
