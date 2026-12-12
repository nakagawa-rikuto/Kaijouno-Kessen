///===Include===///
// 対応するヘッダー
#include "BossWeapon.h"
// BossEnemy
#include "application/Game/Entity/Enemy/BossEnemy/BossEnemy.h"
// Service
#include "Service/Collision.h"
#include "Service/Particle.h"

///-------------------------------------------///
/// 武器の衝突判定・軌跡・表示をまとめて切り替える
///-------------------------------------------///
void BossWeapon::SetActive(bool flag) {
	isActive_ = flag;

	// 武器を有効にしたときはコライダーを登録し、モデルと軌跡を表示する。
	if (isActive_) {
		Service::Collision::AddCollider(this);
		attackParticle_ = Service::Particle::Emit("followflame", object3d_->GetWorldTranslate());
		attackParticle_->SetEmitterPosition(object3d_->GetWorldTranslate());
		object3d_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
	}
	else {
		// 無効化したときは衝突判定から外し、軌跡と表示を終了する。
		Service::Collision::RemoveCollider(this);
		if (attackParticle_) {
			// パーティクルの削除
			attackParticle_->Stop();
			attackParticle_ = nullptr;
		}
		object3d_->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
	}
}

///-------------------------------------------///
/// 武器の描画オブジェクトを解放する
///-------------------------------------------///
BossWeapon::~BossWeapon() {
	object3d_.reset();
}

///-------------------------------------------///
/// 武器モデルと OBB を初期化し、初期表示を透明にする
///-------------------------------------------///
void BossWeapon::Initialize() {
	// Object3Dの初期化
	object3d_ = std::make_unique<Object3d>();
	object3d_->Init(std::make_unique<MiiEngine::Model>(), "BossWeapon");

	// OBBCollider
	OBBCollider::Initialize();
	name_ = MiiEngine::ColliderName::EnemyWeapon;
	SetHalfSize({ 4.0f, 4.0f, 4.0f });

	object3d_->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f }); // 初期状態では透明にしておく
}

///-------------------------------------------///
/// 有効な武器の軌跡とコライダーをモデルの位置に同期する
///-------------------------------------------///
void BossWeapon::Update() {
	if (!isActive_) return;

	// Particleの軌道更新
	if (attackParticle_) {
		attackParticle_->SetEmitterPosition(object3d_->GetWorldTranslate());
	}

	// モデルに合わせて武器の OBB を更新する。
	OBBCollider::Update();
}

///-------------------------------------------///
/// 有効な武器を描画する
///-------------------------------------------///
void BossWeapon::Draw(MiiEngine::BlendMode mode) {
	if (!isActive_) return;

	OBBCollider::Draw(mode);
}

///-------------------------------------------///
/// デバッグ表示インターフェース用の空実装
///-------------------------------------------///
void BossWeapon::Information() {
}

///-------------------------------------------///
/// 武器モデルをボスのモデルに親子付けする
///-------------------------------------------///
void BossWeapon::SetUpParent(BossEnemy* parent) {
	bossEnemy_ = parent;
	object3d_->SetParent(bossEnemy_->GetModelCommon());
}

///-------------------------------------------///
/// 衝突通知を受け取るインターフェース用の空実装
///-------------------------------------------///
void BossWeapon::OnCollision(MiiEngine::Collider* collider) {
	collider;
}
