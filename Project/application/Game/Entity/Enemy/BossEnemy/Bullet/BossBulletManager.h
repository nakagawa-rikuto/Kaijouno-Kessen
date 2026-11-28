#pragma once
/// ===Include=== ///
// Bullet
#include "BossEnemyBullet.h"
// Calculator
#include "Calculator/BossOrbitingOrbsCalculator.h"
#include "application/Game/Entity/Enemy/BossEnemy/Range/BossDangerArea.h"
// C++
#include <memory>
#include <array>
#include <random>
#include <vector>

/// ===前方宣言=== ///
namespace BossComponent {
	struct OrbitingAttackComponent;
	struct MissileAttackComponent;
}
class GroundOcean;
class Player;

///=====================================================/// 
/// BossEnemyの弾の管理クラス
///=====================================================///
class BossBulletManager {
public:

	BossBulletManager() = default;
	~BossBulletManager();
	BossBulletManager(const BossBulletManager&) = delete;
	BossBulletManager& operator=(const BossBulletManager&) = delete;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update(const Vector3& bossPosition, Player& player, GroundOcean& ground, float deltaTime);

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw();

public: /// ===Missiles=== ///

	/// <summary>
	/// ミサイル生成処理
	/// </summary>
	/// <param name="bossTransform"></param>
	/// <param name="target"></param>
	/// <param name="component"></param>
	void SpawnMissile(const MiiEngine::QuaternionTransform& bossTransform, const Vector3& target,
		const BossComponent::MissileAttackComponent& component, float landingAngle, bool aimNearPlayer);

	/// <summary>
	/// ミサイルクリア処理
	/// </summary>
	void ClearMissiles();

#ifdef USE_IMGUI
	void ClearProjectiles();
#endif

public:/// ===OrbitBullet=== ///

	/// <summary>
    /// OrbitBulletの生成
    /// </summary>
	void SpawnOrbitingBullets(const Vector3& position, const BossComponent::OrbitingAttackComponent& component);

	/// <summary>
	/// OrbitBulletの停止
	/// </summary>
	void StopOrbitingBullets();

private:

	/// ===OrbitBullet=== ///
	std::vector<std::unique_ptr<BossEnemyBullet>> orbitingBullets_{};
	// OrbitBulletの位置と向きを計算するクラス
	BossOrbitingOrbsCalculator orbitCalculator_;

	struct Missile {
		std::unique_ptr<BossEnemyBullet> bullet;
		Vector3 start{};
		Vector3 launchControl{};
		Vector3 turnControl{};
		Vector3 target{};
		Vector3 targetOffset{};
		float elapsed = 0.0f;
		float flightDuration = 0.0f;
		float targetTrackingDuration = 0.0f;
		BossDangerArea impactArea;
	};
	std::vector<Missile> missiles_;
	std::mt19937 missileRandom_{ std::random_device{}() };

private:

	/// <summary>
	/// OrbitBulletの更新処理
	/// </summary>
	void UpdateOrbitingBullets(const Vector3& bossPosition, float deltaTime);

	void UpdateMissiles(Player& player, GroundOcean& ground, float deltaTime);
};
