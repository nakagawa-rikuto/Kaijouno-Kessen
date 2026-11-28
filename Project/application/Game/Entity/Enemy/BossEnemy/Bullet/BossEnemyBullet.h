#pragma once
/// ===Include=== ///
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

	BossEnemyBullet() = default;
	~BossEnemyBullet();

	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize()override;
	void Initialize(bool enableContactCollision);

	/// <summary>
	/// 更新
	/// </summary>
	void Update()override;
	// 寿命を管理するステートから、弾の位置と表示・当たり判定を更新する。
	void UpdatePosition(const Vector3& position);

	/// <summary>
	/// 描画処理
	/// </summary>
	/// <param name="mode">ブレンドモード</param>
	void Draw(MiiEngine::BlendMode mode)override;

	/// <summary>
	/// ImGui情報の表示
	/// </summary>
	void Information()override;

	/// <summary>
	/// 生成
	/// </summary>
	/// <param name="translate">生成位置</param>
	/// <param name="lifeTime">生存時間</param>
	void Create(const Vector3& translate, float lifeTime);

public: /// ===衝突判定=== ///

	/// <summary>
	/// 衝突処理
	/// </summary>
	/// <param name="collider">コライダー</param>
	void OnCollision(Collider* collider) override;

private: /// ===変数=== ///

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

private:


	/// <summary>
	/// タイマーの更新処理
	/// </summary>
	void PromoteTimer();
};

