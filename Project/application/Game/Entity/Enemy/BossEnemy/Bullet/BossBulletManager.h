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
	/// <summary>
	/// 周回弾とミサイルの管理を初期状態にする。
	/// </summary>
	BossBulletManager() = default;

	/// <summary>
	/// 保有する弾を解放する。
	/// </summary>
	~BossBulletManager();

	/// <summary>
	/// 弾の所有権を持つ管理オブジェクトのコピーを禁止する。
	/// </summary>
	BossBulletManager(const BossBulletManager&) = delete;

	/// <summary>
	/// 管理中の弾の所有権をコピー代入できないようにする。
	/// </summary>
	BossBulletManager& operator=(const BossBulletManager&) = delete;

	/// <summary>
	/// ボスとプレイヤーの位置を使い、周回弾とミサイルを更新する。
	/// </summary>
	void Update(const Vector3& bossPosition, Player& player, GroundOcean& ground, float deltaTime);

	/// <summary>
	/// 描画インターフェース用の空実装。
	/// </summary>
	void Draw();

public: /// ===Missiles=== ///
	/// <summary>
	/// 着弾予定地点と曲線の制御点を決め、ミサイルと範囲予告を準備する。
	/// </summary>
	/// <param name="bossTransform"></param>
	/// <param name="target"></param>
	/// <param name="component"></param>
	void SpawnMissile(const MiiEngine::QuaternionTransform& bossTransform, const Vector3& target,
		const BossComponent::MissileAttackComponent& component, float landingAngle, bool aimNearPlayer);

	/// <summary>
	/// 飛行中のミサイルと着弾予告をすべて解放する。
	/// </summary>
	void ClearMissiles();

#ifdef USE_IMGUI
	/// <summary>
	/// 手動確認の切り替え時にミサイルと周回弾を解除する。
	/// </summary>
	void ClearProjectiles();
#endif

public:/// ===OrbitBullet=== ///
	/// <summary>
	/// 周回軌道を初期化し、軌道上の各初期位置に弾を生成する。
	/// </summary>
	void SpawnOrbitingBullets(const Vector3& position, const BossComponent::OrbitingAttackComponent& component);

	/// <summary>
	/// 管理中の周回弾をすべて解放する。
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
	/// 周回位置を弾へ反映し、周回時間が終わったら弾を解放する。
	/// </summary>
	void UpdateOrbitingBullets(const Vector3& bossPosition, float deltaTime);

	/// <summary>
	/// 着弾地点の追尾と飛行を更新し、着弾した弾の範囲ダメージを判定する。
	/// </summary>
	void UpdateMissiles(Player& player, GroundOcean& ground, float deltaTime);
};
