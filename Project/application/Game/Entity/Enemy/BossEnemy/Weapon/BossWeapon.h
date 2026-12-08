#pragma once
/// ===Include=== ///
// OBB
#include <Engine/Collider/OBBCollider.h>

/// ===前方宣言=== ///
class BossEnemy;
namespace MiiEngine {
	class ParticleGroup;
}

///=====================================================///
/// BossWeapon
///=====================================================///
class BossWeapon : public MiiEngine::OBBCollider {
public:
	/// <summary>
	/// ボスの武器を初期状態にする。
	/// </summary>
	BossWeapon() = default;

	/// <summary>
	/// 武器の描画オブジェクトを解放する。
	/// </summary>
	~BossWeapon() override;

	/// <summary>
	/// 武器モデルと OBB を初期化し、初期表示を透明にする。
	/// </summary>
	void Initialize() override;

	/// <summary>
	/// 有効な武器の軌跡とコライダーをモデルの位置に同期する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 有効な武器を描画する。
	/// </summary>
	/// <param name="mode">描画に使用するブレンドモード。</param>
	void Draw(MiiEngine::BlendMode mode) override;

	/// <summary>
	/// デバッグ表示インターフェース用の空実装。
	/// </summary>
	void Information() override;

	/// <summary>
	/// 武器モデルをボスのモデルに親子付けする。
	/// </summary>
	/// <param name="parent">親として設定するボスエネミーへのポインター。</param>
	void SetUpParent(BossEnemy* parent);

public: /// ===衝突処理=== ///
	/// <summary>
	/// 衝突通知を受け取るインターフェース用の空実装。
	/// </summary>
	/// <param name="collider">衝突した相手の Collider オブジェクトを指すポインター。</param>
	void OnCollision(MiiEngine::Collider* collider) override;

public: /// ===Getter=== ///
	/// <summary>
	/// 武器モデルのワールド位置を返す。
	/// </summary>
	/// <returns>ワールド座標系での平行移動を表すVector3への定数参照。</returns>
	const Vector3& GetWorldTranslate() const { return object3d_->GetWorldTranslate(); }

public: /// ===Setter=== ///
	/// <summary>
	/// 武器の衝突判定・軌跡・表示をまとめて切り替える。
	/// </summary>
	void SetActive(bool flag);

private: /// ===メンバ変数=== ///
	// BossEnemy
	BossEnemy* bossEnemy_ = nullptr;
	// Colliderのアクティブ
	bool isActive_ = false;
	// ParticleGroup
	MiiEngine::ParticleGroup* attackParticle_ = nullptr;
};
