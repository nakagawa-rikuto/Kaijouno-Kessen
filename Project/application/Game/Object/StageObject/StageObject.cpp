///===Include===///
// 対応するヘッダー
#include "StageObject.h"
// Service
#include "Service/Collision.h"

///-------------------------------------------///
/// デストラクタ
///-------------------------------------------///
StageObject::~StageObject() {
	object3d_.reset();
}

///-------------------------------------------///
/// 初期化処理（呼び出し用）
///-------------------------------------------///
void StageObject::GameInit(const std::string& modelName) {
	// Object3dの生成
	object3d_ = std::make_unique<Object3d>();

	// 初期化
	object3d_->Init(std::make_unique<MiiEngine::Model>(), modelName);

	// 初期化処理
	GameObject::Initialize();
	name_ = MiiEngine::ColliderName::Object; // コライダー名を設定

	// コライダーサービスに登録
	Service::Collision::AddCollider(this);
}

///-------------------------------------------///
/// 初期化
///-------------------------------------------///
void StageObject::Initialize() {
	// GameObjectの初期化
	GameObject::Initialize();
}

///-------------------------------------------///
/// 更新
///-------------------------------------------///
void StageObject::Update() {
	// GameObjectの更新
	GameObject::Update();
}

///-------------------------------------------///
/// 浮力計算に使う形状と比重を設定する。
///-------------------------------------------///
void StageObject::EnableBuoyancy(const Vector3& halfSize, float relativeDensity) {
	OceanBuoyancy buoyancy;
	if (buoyancy.SetShape(halfSize, relativeDensity)) {
		SetHalfSize(halfSize);
		buoyancy_ = buoyancy;
	}
}

///-------------------------------------------///
/// 海面の状態と経過時間に応じて浮力を反映する。
///-------------------------------------------///
void StageObject::UpdateBuoyancy(const GroundOcean& ocean, float deltaTime) {
	if (buoyancy_) {
		buoyancy_->Update(transform_, ocean, deltaTime);
	}
}

///-------------------------------------------///
/// 描画
///-------------------------------------------///
void StageObject::Draw(MiiEngine::BlendMode mode) {
	// GameObjectの描画
	GameObject::Draw(mode);
}

///-------------------------------------------///
/// 衝突処理
///-------------------------------------------///
void StageObject::OnCollision(MiiEngine::Collider* collider) {
	collider;
}

