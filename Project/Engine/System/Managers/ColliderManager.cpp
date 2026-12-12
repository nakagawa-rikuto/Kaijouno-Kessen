///===Include===///
// 対応するヘッダー
#include "ColliderManager.h"
// c++
#include <algorithm>
// ColliderType
#include "Engine/Collider/SphereCollider.h"
#include "Engine/Collider/AABBCollider.h"
#include "Engine/Collider/OBBCollider.h"
// Math
#include "Math/sMath.h"

namespace MiiEngine {
	///-------------------------------------------///
	/// Setter
	///-------------------------------------------///
	// Lightの設定
	void ColliderManager::SetLight(LightType type) {
		for (auto itA = colliders_.begin(); itA != colliders_.end(); ++itA) {
			(*itA)->SetLight(type);
		}
	}

	///-------------------------------------------///
	/// 描画に使うライト情報を設定する。
	///-------------------------------------------///
	void ColliderManager::SetLightData(LightInfo light) {
		for (auto itA = colliders_.begin(); itA != colliders_.end(); ++itA) {
			(*itA)->SetLightData(light);
		}
	}

	///-------------------------------------------///
	/// 削除リクエストが行われているかを確認する
	///-------------------------------------------///
	bool ColliderManager::IsPendingRemoval(Collider* collider) const {
		return (collider != nullptr) && (pendingRemovals_.find(collider) != pendingRemovals_.end());
	}

	///-------------------------------------------///
	/// デストラクタ
	///-------------------------------------------///
	ColliderManager::~ColliderManager() { colliders_.clear(); }

	///-------------------------------------------///
	/// 初期化
	///-------------------------------------------///
	void ColliderManager::Initialize() {
		// null初期化
		for (int i = 0; i < TypeCount; ++i) {
			for (int j = 0; j < TypeCount; ++j) {
				collisionTable_[i][j] = nullptr;
			}
		}

		// 判定関数の登録
		collisionTable_[(int)ColliderType::Sphere][(int)ColliderType::Sphere] = &ColliderManager::Sphere_Sphere;
		collisionTable_[(int)ColliderType::AABB][(int)ColliderType::AABB] = &ColliderManager::AABB_AABB;
		collisionTable_[(int)ColliderType::OBB][(int)ColliderType::OBB] = &ColliderManager::OBB_OBB;

		collisionTable_[(int)ColliderType::Sphere][(int)ColliderType::AABB] = &ColliderManager::Sphere_AABB;
		collisionTable_[(int)ColliderType::AABB][(int)ColliderType::Sphere] = &ColliderManager::AABB_Sphere;
		collisionTable_[(int)ColliderType::OBB][(int)ColliderType::Sphere] = &ColliderManager::OBB_Sphere;
		collisionTable_[(int)ColliderType::Sphere][(int)ColliderType::OBB] = &ColliderManager::Sphere_OBB;

		collisionTable_[(int)ColliderType::AABB][(int)ColliderType::OBB] = &ColliderManager::AABB_OBB;
		collisionTable_[(int)ColliderType::OBB][(int)ColliderType::AABB] = &ColliderManager::OBB_AABB;
	}

	///-------------------------------------------///
	/// リセット
	///-------------------------------------------///
	void ColliderManager::Reset() {
		// リストを空っぽにする
		colliders_.clear();
	}

	///-------------------------------------------///
	/// 削除
	///-------------------------------------------///
	void ColliderManager::RemoveCollider(Collider* collider) {
		//引数コライダーを削除
		colliders_.remove(collider);
	}

	///-------------------------------------------///
	/// 削除リクエスト
	///-------------------------------------------///
	void ColliderManager::RequestRemoveCollider(Collider* collider) {
		if (collider == nullptr) return;
		pendingRemovals_.insert(collider);
	}

	///-------------------------------------------///
	/// コライダーの追加
	///-------------------------------------------///
	void ColliderManager::AddCollider(Collider* collider) {
		// 引数のコライダーをpush_back
		colliders_.push_back(collider);
	}

	///-------------------------------------------///
	/// ペアの当たり判定
	///-------------------------------------------///
	void ColliderManager::CheckPairCollision(Collider* colliderA, Collider* colliderB) {
		// 保留中なら判定をスキップ
		if (IsPendingRemoval(colliderA) || IsPendingRemoval(colliderB)) return;

		int typeA = static_cast<int>(colliderA->GetColliderType());
		int typeB = static_cast<int>(colliderB->GetColliderType());

		auto func = collisionTable_[typeA][typeB];
		if (!func) return;

		bool isHit = (this->*func)(colliderA, colliderB);

		colliderA->SetIsCollision(isHit);
		colliderB->SetIsCollision(isHit);

		if (isHit) {
			colliderA->OnCollision(colliderB);
			colliderB->OnCollision(colliderA);
		}
	}

	///-------------------------------------------///
	/// 全てのColliderの当たり判定
	///-------------------------------------------///
	void ColliderManager::CheckAllCollisions() {
		for (auto itA = colliders_.begin(); itA != colliders_.end(); ++itA) {
			auto itB = itA;
			++itB;
			for (; itB != colliders_.end(); ++itB) {
				CheckPairCollision(*itA, *itB);
			}
		}

		// 当たり判定の後で保留削除を反映
		ProcessPendingRemovals();
	}

	///-------------------------------------------///
	/// 衝突判定関数
	///-------------------------------------------///
	bool ColliderManager::Sphere_Sphere(Collider* a, Collider* b) { return SphereToSphereCollision(static_cast<SphereCollider*>(a), static_cast<SphereCollider*>(b)); }
	bool ColliderManager::AABB_AABB(Collider* a, Collider* b) { return AABBToAABBCollision(static_cast<AABBCollider*>(a), static_cast<AABBCollider*>(b)); }
	bool ColliderManager::OBB_OBB(Collider* a, Collider* b) { return OBBToOBBCollision(static_cast<OBBCollider*>(a), static_cast<OBBCollider*>(b)); }
	///-------------------------------------------///
	/// 球と軸平行ボックスの衝突を判定する。
	///-------------------------------------------///
	bool ColliderManager::Sphere_AABB(Collider* a, Collider* b) { return SphereToAABBCollision(static_cast<SphereCollider*>(a), static_cast<AABBCollider*>(b)); }
	///-------------------------------------------///
	/// 引数を球、軸平行ボックスの順に渡して衝突を判定する。
	///-------------------------------------------///
	bool ColliderManager::AABB_Sphere(Collider* a, Collider* b) { return SphereToAABBCollision(static_cast<SphereCollider*>(b), static_cast<AABBCollider*>(a)); }
	bool ColliderManager::AABB_OBB(Collider* a, Collider* b) { return AABBToOBBCollision(static_cast<AABBCollider*>(a), static_cast<OBBCollider*>(b)); }
	bool ColliderManager::OBB_AABB(Collider* a, Collider* b) { return AABBToOBBCollision(static_cast<AABBCollider*>(b), static_cast<OBBCollider*>(a)); }
	///-------------------------------------------///
	/// 球と有向ボックスの衝突を判定する。
	///-------------------------------------------///
	bool ColliderManager::Sphere_OBB(Collider* a, Collider* b) { return SphereToOBBCollision(static_cast<SphereCollider*>(a), static_cast<OBBCollider*>(b)); }
	///-------------------------------------------///
	/// 引数を球、有向ボックスの順に渡して衝突を判定する。
	///-------------------------------------------///
	bool ColliderManager::OBB_Sphere(Collider* a, Collider* b) { return SphereToOBBCollision(static_cast<SphereCollider*>(b), static_cast<OBBCollider*>(a)); }

	///-------------------------------------------///
	/// 当たり判定の関数
	///-------------------------------------------///
	// 球と球
	bool ColliderManager::SphereToSphereCollision(SphereCollider* a, SphereCollider* b) {
		Sphere s1 = a->GetSphere();
		Sphere s2 = b->GetSphere();

		Vector3 diff = s1.center - s2.center;
		float distSq = Dot(diff);
		float radiusSum = s1.radius + s2.radius;

		// 判定
		if (distSq <= (radiusSum * radiusSum)) {
			return true;
		} else {
			return false;
		}
	}
	///-------------------------------------------///
	/// AABBとAABB
	///-------------------------------------------///
	bool ColliderManager::AABBToAABBCollision(AABBCollider* a, AABBCollider* b) {
		AABB aabb1 = a->GetAABB();
		AABB aabb2 = b->GetAABB();

		return (aabb1.min.x <= aabb2.max.x && aabb1.max.x >= aabb2.min.x) &&
			(aabb1.min.y <= aabb2.max.y && aabb1.max.y >= aabb2.min.y) &&
			(aabb1.min.z <= aabb2.max.z && aabb1.max.z >= aabb2.min.z);
	}
	///-------------------------------------------///
	/// OBBとOBB
	///-------------------------------------------///
	bool ColliderManager::OBBToOBBCollision(OBBCollider* a, OBBCollider* b) {
		OBB aCol = a->GetOBB();
		OBB bCol = b->GetOBB();

		return OBBSATCollision(aCol, bCol);
	}
	///-------------------------------------------///
	/// 球とAABB
	///-------------------------------------------///
	bool ColliderManager::SphereToAABBCollision(SphereCollider* sphere, AABBCollider* aabb) {
		Sphere sphereCol = sphere->GetSphere();
		AABB aabbCol = aabb->GetAABB();

		Vector3 closestPoint = {
			std::clamp(sphereCol.center.x, aabbCol.min.x, aabbCol.max.x),
			std::clamp(sphereCol.center.y, aabbCol.min.y, aabbCol.max.y),
			std::clamp(sphereCol.center.z, aabbCol.min.z, aabbCol.max.z)
		};

		Vector3 diff = sphereCol.center - closestPoint;

		// 衝突の判定
		if (Dot(diff) <= (sphereCol.radius * sphereCol.radius)) {
			return true;
		} else {
			return false;
		}
	}
	///-------------------------------------------///
	/// AABBとOBB
	///-------------------------------------------///
	bool ColliderManager::AABBToOBBCollision(AABBCollider* aabb, OBBCollider* obb) {
		AABB aabbCol = aabb->GetAABB();
		OBB obbCol = obb->GetOBB();

		// AABBをOBBに変換
		OBB fakeAABB = {};
		fakeAABB.center = (aabbCol.min + aabbCol.max) * 0.5f;
		fakeAABB.halfSize = (aabbCol.max - aabbCol.min) * 0.5f;
		fakeAABB.axis[0] = { 1.0f, 0.0f, 0.0f };
		fakeAABB.axis[1] = { 0.0f, 1.0f, 0.0f };
		fakeAABB.axis[2] = { 0.0f, 0.0f, 1.0f };

		return OBBSATCollision(fakeAABB, obbCol);
	}
	///-------------------------------------------///
	/// 球とOBB
	///-------------------------------------------///
	bool ColliderManager::SphereToOBBCollision(SphereCollider* sphere, OBBCollider* obb) {
		Sphere sphereCol = sphere->GetSphere();
		OBB obbCol = obb->GetOBB();

		Vector3 dir = sphereCol.center - obbCol.center;
		Vector3 closest = obbCol.center;

		// OBB空間における最近点を計算
		for (int i = 0; i < 3; ++i) {
			float axisExtent = 0.0f;

			if (i == 0) axisExtent = obbCol.halfSize.x;
			else if (i == 1) axisExtent = obbCol.halfSize.y;
			else if (i == 2) axisExtent = obbCol.halfSize.z;

			float dist = Dot(dir, obbCol.axis[i]);
			dist = std::clamp(dist, -axisExtent, axisExtent);

			closest += obbCol.axis[i] * dist;
		}

		Vector3 diff = sphereCol.center - closest;

		// 衝突判定
		if (Dot(diff) <= (sphereCol.radius * sphereCol.radius)) {
			return true;
		} else {
			return false;
		}
	}

	///-------------------------------------------///
	/// SATによるOBBvsOBB判定
	///-------------------------------------------///
	bool ColliderManager::OBBSATCollision(const OBB& a, const OBB& b) {
		const float EPSILON = 1e-6f;

		Vector3 axes[15] = {};
		int axisCount = 0;

		// 3軸 + 3軸
		for (int i = 0; i < 3; ++i) {
			axes[axisCount++] = a.axis[i];
			axes[axisCount++] = b.axis[i];
		}

		// 交差軸
		for (int i = 0; i < 3; ++i) {
			for (int j = 0; j < 3; ++j) {
				Vector3 cross = Math::Cross(a.axis[i], b.axis[j]);
				if (Dot(cross) > EPSILON) {
					axes[axisCount++] = Normalize(cross);
				}
			}
		}

		for (int i = 0; i < axisCount; ++i) {
			const Vector3& axis = axes[i];

			float aMin, aMax, bMin, bMax;
			ProjectOBBOntoAxis(a, axis, aMin, aMax);
			ProjectOBBOntoAxis(b, axis, bMin, bMax);

			if (aMax < bMin || bMax < aMin) {
				return false; // 分離軸あり → 衝突していない
			}
		}

		return true; // 全軸で重なりあり → 衝突
	}
	///-------------------------------------------///
	/// OBB（向き付き境界ボックス）を指定した軸に射影し、軸上の最小・最大スカラー値を計算します。
	///-------------------------------------------///
	void ColliderManager::ProjectOBBOntoAxis(const OBB& obb, const Vector3& axis, float& outMin, float& outMax) {
		float centerProjection = Dot(obb.center, axis);

		float extents =
			std::abs(Dot(obb.axis[0] * obb.halfSize.x, axis)) +
			std::abs(Dot(obb.axis[1] * obb.halfSize.y, axis)) +
			std::abs(Dot(obb.axis[2] * obb.halfSize.z, axis));

		outMin = centerProjection - extents;
		outMax = centerProjection + extents;
	}

	///-------------------------------------------///
	/// 削除リクエストの処理
	///-------------------------------------------///
	void ColliderManager::ProcessPendingRemovals() {
		for (auto c : pendingRemovals_) {
			colliders_.remove(c);

			// 所有ポリシー次第で delete する場合はここで行う
			// delete c;
		}
		pendingRemovals_.clear();
	}
}