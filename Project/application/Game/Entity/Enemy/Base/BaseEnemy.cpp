///===Include===///
// 対応するヘッダー
#include "BaseEnemy.h"
// Player
#include "application/Game/Entity/Player/Player.h"
// Service
#include "Service/Camera.h"
#include "Service/Collision.h"
// Math
#include "Math/sMath.h"
#include "Math/EasingMath.h"

///-------------------------------------------///
/// 無敵タイマーを設定し、無敵状態を開始する
///-------------------------------------------///
void BaseEnemy::SetInvincibleTime() {
	invincibleInfo_.timer = invincibleInfo_.time;
	invincibleInfo_.isInvincible = true;
}

///-------------------------------------------///
/// コライダーを衝突判定に登録または登録解除する
///-------------------------------------------///
void BaseEnemy::SetColliderActive(bool isActive) {
	if (isActive) {
		Service::Collision::AddCollider(this);
	} else {
		Service::Collision::RemoveCollider(this);
	}
}

///-------------------------------------------///
/// コライダーの登録を解除し、描画オブジェクトを解放する
///-------------------------------------------///
BaseEnemy::~BaseEnemy() {
	// シーンの衝突判定から敵を外し、モデルを解放する。
	Service::Collision::RemoveCollider(this);
	object3d_.reset();
}

///-------------------------------------------///
/// カメラを取得し、敵のコライダーを初期化して登録する
///-------------------------------------------///
void BaseEnemy::Initialize() {
	// カメラの取得
	camera_ = Service::Camera::GetActiveCamera();

	// GameCharacter
	GameCharacter::Initialize();
	name_ = MiiEngine::ColliderName::Enemy;

	// Colliderに登録
	Service::Collision::AddCollider(this);
}

///-------------------------------------------///
/// 共通のキャラクター更新を呼び出し、モデルやアニメーションに反映する
///-------------------------------------------///
void BaseEnemy::UpdateAnimation() {
	// GameCharacterの更新
	GameCharacter::Update();
}

///-------------------------------------------///
/// キャラクター共通の描画処理で敵を描画する
///-------------------------------------------///
void BaseEnemy::Draw(MiiEngine::BlendMode mode) {
	// GameCharacterの描画
	GameCharacter::Draw(mode);
}

///-------------------------------------------///
/// 衝突フラグを立て、キャラクター共通の衝突処理を実行する
///-------------------------------------------///
void BaseEnemy::OnCollision(MiiEngine::Collider* collider) {
	// 攻撃用のフラグを立てる
	isCollision_ = true;

	// GameCharacterの衝突
	GameCharacter::OnCollision(collider);

	// 早期リターン
	if (baseInfo_.isDead) {
		return;
	}
}

///-------------------------------------------///
/// 指定方向の水平成分を向くように回転を補間する
///-------------------------------------------///
void BaseEnemy::UpdateRotationTowards(const Vector3& direction, float slerpT) {
	// 方向ベクトルのY成分を0にして水平方向のみを考慮
	Vector3 horizontalDir = { direction.x, 0.0f, direction.z };

	// 値が小さすぎる場合は何もしない
	if (Length(horizontalDir) < 0.01f) return;

	// forward方向からターゲットクォータニオンを作成(Y軸回転のみ)
	Quaternion targetRotation = Math::LookRotation(horizontalDir, Vector3(0.0f, 1.0f, 0.0f));

	// Quaternionの内積で類似度を計算
	float dotProduct = Dot(transform_.rotate, targetRotation);
	float absDot = std::abs(dotProduct);

	// 回転同士の内積が十分大きければ、向きが一致したと判定する。
	if (absDot > 0.99f) {
		isRotationComplete_ = true;
		return; // 既に向いているので処理終了
	}

	// 回転が完了していない場合はフラグをリセット
	isRotationComplete_ = false;

	// SLerp補間
	Quaternion result = Math::SLerp(transform_.rotate, targetRotation, slerpT);
	transform_.rotate = Normalize(result); // 正規化でスケール崩れ防止
}
