///===Include===///
// 対応するヘッダー
#include "BossEnemyBullet.h"
// Service
#include "Service/Particle.h"
#include "Service/Collision.h"
#include "Service/DeltaTime.h"

///-------------------------------------------///
/// モデルを解放し、コライダーと軌跡パーティクルを解除する
///-------------------------------------------///
BossEnemyBullet::~BossEnemyBullet() {
	object3d_.reset();
	Service::Collision::RemoveCollider(this);

	// パーティクルの停止
	if (bulletParticle_) {
		bulletParticle_->Stop();
		bulletParticle_ = nullptr;
	}
}

///-------------------------------------------///
/// 接触判定を有効にした状態で弾を初期化する
///-------------------------------------------///
void BossEnemyBullet::Initialize() {
	Initialize(true);
}

///-------------------------------------------///
/// 弾のモデルと球形コライダーを初期化し、指定に応じて接触判定に登録する
///-------------------------------------------///
void BossEnemyBullet::Initialize(bool enableContactCollision) {
	// Object3dの初期化
	object3d_ = std::make_unique<Object3d>();
	object3d_->Init(std::make_unique<MiiEngine::Model>(), "sphere", MiiEngine::LightType::None);

	// SphereColliderの初期化
	SphereCollider::Initialize();
	name_ = MiiEngine::ColliderName::EnemyBullet;
	SphereCollider::SetRadius(kCollisionRadius);

	// コライダーに登録
	if (enableContactCollision) {
		Service::Collision::AddCollider(this);
	}

	// 描画オブジェクトへ初期状態を反映する。
	object3d_->Update();
}

///-------------------------------------------///
/// 生存中の弾の残り時間と位置を更新する
///-------------------------------------------///
void BossEnemyBullet::Update() {
	// 生存している場合のみ更新処理を行う
	if (info_.isAlive) {
		PromoteTimer();
		UpdatePosition(transform_.translate);
	}
}

///-------------------------------------------///
/// 弾の位置を設定し、軌跡とコライダーを追従させる
///-------------------------------------------///
void BossEnemyBullet::UpdatePosition(const Vector3& position) {
	transform_.translate = position;
	if (bulletParticle_) {
		bulletParticle_->SetEmitterPosition(position);
	}

	// 移動後の位置に球形コライダーを同期する。
	SphereCollider::Update();
}

///-------------------------------------------///
/// 描画インターフェース用の空実装
///-------------------------------------------///
void BossEnemyBullet::Draw(MiiEngine::BlendMode mode) {
	mode;
}

///-------------------------------------------///
/// デバッグ表示インターフェース用の空実装
///-------------------------------------------///
void BossEnemyBullet::Information() {
}

///-------------------------------------------///
/// 弾の初期位置と寿命を設定し、軌跡パーティクルを再生する
///-------------------------------------------///
void BossEnemyBullet::Create(const Vector3& translate, float lifeTim) {
	// 位置の設定
	transform_.translate = translate;

	// 生存フラグの設定
	info_.isAlive = true;
	info_.lifeTime = lifeTim;
	lifeTimer_ = info_.lifeTime;

	// パーティクルの停止
	if (bulletParticle_) {
		bulletParticle_->Stop();
		bulletParticle_ = nullptr;
	}

	// パーティクルの再生
	bulletParticle_ = Service::Particle::Emit("followflame", transform_.translate);
	bulletParticle_->SetEmitterPosition(transform_.translate);
}

///-------------------------------------------///
/// 衝突通知を受け取るインターフェース用の空実装
///-------------------------------------------///
void BossEnemyBullet::OnCollision(Collider* collider) {
	collider;
}

///-------------------------------------------///
/// 寿命タイマーを減らし、時間切れの弾を非生存状態にする
///-------------------------------------------///
void BossEnemyBullet::PromoteTimer() {
	// ライフタイマーの減少
	lifeTimer_ -= Service::DeltaTime::GetDeltaTime();
	if (lifeTimer_ <= 0.0f) {
		// 生存時間が0.0fになったら削除。
		info_.isAlive = false;
	}
}
