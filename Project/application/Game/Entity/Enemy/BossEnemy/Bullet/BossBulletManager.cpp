///===Include===///
// 対応するヘッダー
#include "BossBulletManager.h"
// サービス
#include "Service/Audio.h"
// Component
#include "application/Game/Entity/Enemy/BossEnemy/Component/BossComponent.h"
#include "application/Game/Entity/Player/Player.h"
#include "application/Game/Object/GameGround/GroundOcean.h"
// 数学
#include "Math/sMath.h"
// C++
#include <algorithm>
#include <cmath>
#include <random>

///-------------------------------------------///
/// 保有する弾を解放する
///-------------------------------------------///
BossBulletManager::~BossBulletManager() {
	// Orbiting弾の解放
	for (auto& b : orbitingBullets_) {
		b.reset();
	}
}

///-------------------------------------------///
/// ボスとプレイヤーの位置を使い、周回弾とミサイルを更新する
///-------------------------------------------///
void BossBulletManager::Update(const Vector3& bossPosition, Player& player, GroundOcean& ground, float deltaTime) {
	// Orbiting弾の更新
	UpdateOrbitingBullets(bossPosition, deltaTime);
	UpdateParabolicBullets();

	// 追尾中のミサイルを移動させ、着弾を処理する。
	UpdateMissiles(player, ground, deltaTime);
}

///-------------------------------------------///
/// 描画インターフェース用の空実装
///-------------------------------------------///
void BossBulletManager::Draw() {}

///-------------------------------------------///
/// 着弾予定地点と曲線の制御点を決め、ミサイルと範囲予告を準備する
///-------------------------------------------///
void BossBulletManager::SpawnMissile(const MiiEngine::QuaternionTransform& bossTransform, const Vector3& target,
	const BossComponent::MissileAttackComponent& component, float landingAngle, bool aimNearPlayer) {
	// 飛行時間と着弾範囲の設定を有効な値に収める。
	const float duration = (std::max)(component.flightDuration, 0.1f);
	const float impactRadius = (std::max)(component.impactRadius, 0.0f);
	const float spreadRadius = (std::max)(component.landingSpreadRadius, 0.05f);

	// 着弾点のばらつきと発射レーンを決める。
	std::uniform_real_distribution<float> pathVariation(-1.0f, 1.0f);
	std::uniform_real_distribution<float> radialFraction(0.001f, 1.0f);
	const float radiusLimit = aimNearPlayer && impactRadius > 0.0f ? (std::min)(impactRadius, spreadRadius) : spreadRadius;
	const float distance = radiusLimit * std::sqrt(radialFraction(missileRandom_));
	const float lane = pathVariation(missileRandom_);
	const Vector3 right = Math::RotateVector({ 1.0f, 0.0f, 0.0f }, bossTransform.rotate);

	// 発射位置と着弾予定地点を弾のデータに保存する。
	auto& missile = missiles_.emplace_back();
	missile.targetOffset = { distance * std::cos(landingAngle), 0.0f, distance * std::sin(landingAngle) };
	missile.target = target + missile.targetOffset;
	missile.start = bossTransform.translate + Math::RotateVector({ lane * 4.0f, 4.0f, -7.5f }, bossTransform.rotate);

	// 最初は背中側に抜け、その後は弾ごとに異なる高さと横幅で旋回する。
	missile.launchControl = missile.start + Math::RotateVector(
		{ lane * 8.0f, 12.0f + pathVariation(missileRandom_) * 4.0f, -14.0f }, bossTransform.rotate);
	constexpr float kTurnProgress = 0.55f;
	missile.turnControl = Math::Lerp(missile.start, missile.target, kTurnProgress)
		+ right * (lane * 14.0f + pathVariation(missileRandom_) * 12.0f)
		+ Vector3{ 0.0f, 24.0f + pathVariation(missileRandom_) * 8.0f, 0.0f };
	missile.flightDuration = duration * (1.0f + pathVariation(missileRandom_) * 0.12f);
	missile.targetTrackingDuration = duration * 0.30f;
	missile.impactArea.SetRadius(impactRadius);

	// 飛行中は既存の弾と軌跡を使い、ダメージは着弾エリアで判定する。
	missile.bullet = std::make_unique<BossEnemyBullet>();
	missile.bullet->Initialize(false);
	missile.bullet->Create(missile.start, missile.flightDuration);
}

///-------------------------------------------///
/// 飛行中のミサイルと着弾予告をすべて解放する
///-------------------------------------------///
void BossBulletManager::ClearMissiles() {
	// ミサイル弾の解放
	missiles_.clear();
}

///-------------------------------------------///
/// 放物線攻撃の弾を生成し、寿命と更新を管理する。
///-------------------------------------------///
std::uint64_t BossBulletManager::SpawnParabolicBullet(const Vector3& position, float lifeTime, float radius) {
	auto bullet = std::make_unique<BossEnemyBullet>();
	bullet->Initialize();
	bullet->SetRadius(radius);
	bullet->Create(position, lifeTime);
	const std::uint64_t id = nextParabolicBulletId_++;
	parabolicBullets_.push_back({ id, std::move(bullet) });
	return id;
}

///-------------------------------------------///
/// 管理中の放物線弾の位置を更新する。寿命切れなどで弾がない場合は何もしない。
///-------------------------------------------///
void BossBulletManager::UpdateParabolicBulletPosition(std::uint64_t bulletId, const Vector3& position) {
	const auto bullet = std::find_if(parabolicBullets_.begin(), parabolicBullets_.end(),
		[bulletId](const ParabolicBullet& managedBullet) { return managedBullet.id == bulletId; });
	if (bullet != parabolicBullets_.end() && bullet->bullet->IsAlive()) {
		bullet->bullet->UpdatePosition(position);
	}
}

///-------------------------------------------///
/// 指定した放物線弾を管理対象から削除する。
///-------------------------------------------///
void BossBulletManager::RemoveParabolicBullet(std::uint64_t bulletId) {
	if (bulletId == 0) return;

	// 寿命が尽きた放物弾を管理対象から外す。
	std::erase_if(parabolicBullets_, [bulletId](const ParabolicBullet& managedBullet) {
		return managedBullet.id == bulletId;
	});
}

///-------------------------------------------///
/// 放物線攻撃の弾を更新し、寿命が切れた弾を解放する。
///-------------------------------------------///
void BossBulletManager::UpdateParabolicBullets() {
	for (auto& managedBullet : parabolicBullets_) {
		managedBullet.bullet->Update();
	}
	std::erase_if(parabolicBullets_, [](const ParabolicBullet& managedBullet) {
		return !managedBullet.bullet->IsAlive();
	});
}

#ifdef USE_IMGUI
///-------------------------------------------///
/// 手動確認の切り替え時にミサイルと周回弾を解除する
///-------------------------------------------///
void BossBulletManager::ClearProjectiles() {
	ClearMissiles();
	StopOrbitingBullets();
	parabolicBullets_.clear();
}
#endif

///-------------------------------------------///
/// 周回軌道を初期化し、軌道上の各初期位置に弾を生成する
///-------------------------------------------///
void BossBulletManager::SpawnOrbitingBullets(const Vector3& position,
	const BossComponent::OrbitingAttackComponent& component) {
	// 攻撃開始
	orbitCalculator_.Initialize(component);
	orbitCalculator_.StartAttack(position);

	// 計算情報の取得
	const auto& bulletInfos = orbitCalculator_.GetBulletInfo();

	// 取得した情報に基づいて実体の弾を生成する
	orbitingBullets_.clear();
	orbitingBullets_.reserve(bulletInfos.size());
	for (const auto& info : bulletInfos) {
		auto bullet = std::make_unique<BossEnemyBullet>();
		bullet->Initialize();
		bullet->Create(info.position, component.lifeTime);
		orbitingBullets_.push_back(std::move(bullet));
	}
}

///-------------------------------------------///
/// 管理中の周回弾をすべて解放する
///-------------------------------------------///
void BossBulletManager::StopOrbitingBullets() {
	orbitingBullets_.clear();
}

///-------------------------------------------///
/// 周回位置を弾へ反映し、周回時間が終わったら弾を解放する
///-------------------------------------------///
void BossBulletManager::UpdateOrbitingBullets(const Vector3& bossPosition, float deltaTime) {
	if (orbitingBullets_.empty()) {
		return;
	}

	// 周回軌道を進め、終了した場合は弾を解放する。
	orbitCalculator_.Update(bossPosition, deltaTime);
	if (!orbitCalculator_.IsActive()) {
		StopOrbitingBullets();
		return;
	}

	// 軌道上の座標を各弾の描画と当たり判定に反映する。
	const auto& bulletInfos = orbitCalculator_.GetBulletInfo();
	for (size_t i = 0; i < orbitingBullets_.size(); ++i) {
		auto& bullet = orbitingBullets_[i];
		bullet->SetTranslate(bulletInfos[i].position);
		bullet->Update();
	}
}

///-------------------------------------------///
/// 着弾地点の追尾と飛行を更新し、着弾した弾の範囲ダメージを判定する
///-------------------------------------------///
void BossBulletManager::UpdateMissiles(Player& player, GroundOcean& ground, float deltaTime) {
	const Vector3 playerPosition = player.GetTransform().translate;
	const Vector3 groundTarget{ playerPosition.x, player.GetGroundYPos(), playerPosition.z };
	for (auto& missile : missiles_) {
		// 各弾が追尾を終えた時点で着地点を固定する。
		const bool wasTracking = missile.elapsed < missile.targetTrackingDuration;
		if (wasTracking) {
			missile.target = groundTarget + missile.targetOffset;
		}
		missile.elapsed += deltaTime;
		const float t = (std::min)(missile.elapsed / missile.flightDuration, 1.0f);
		if (wasTracking && missile.elapsed >= missile.targetTrackingDuration) {
			missile.impactArea.SetPosition(missile.target);
			if (t < 1.0f) {
				missile.impactArea.Show();
			}
		}

		// 3 次ベジェ曲線に沿って弾と軌跡を移動させる。
		const Vector3 a = Math::Lerp(missile.start, missile.launchControl, t);
		const Vector3 b = Math::Lerp(missile.launchControl, missile.turnControl, t);
		const Vector3 c = Math::Lerp(missile.turnControl, missile.target, t);
		const Vector3 position = Math::Lerp(Math::Lerp(a, b, t), Math::Lerp(b, c, t), t);
		missile.bullet->SetTranslate(position);
		missile.bullet->Update();
		if (t < 1.0f) {
			continue;
		}

		// 着弾予告を消し、水しぶきと範囲ダメージを処理する。
		missile.impactArea.Hide();
		missile.bullet.reset();
		const auto& impactPosition = missile.impactArea.GetPosition();
		Service::Audio::StartSound("BossMissileSplash");
		constexpr float kImpactRadius = 3.0f;
		constexpr float kImpactStrength = 1.5f;
		ground.AddImpactSplash(impactPosition, kImpactRadius, kImpactStrength);
		if (missile.impactArea.Contains(playerPosition)) {
			player.ReceiveDamage(1, impactPosition);
		}
	}

	// 着弾処理を終えたミサイルを取り除く。
	std::erase_if(missiles_, [](const Missile& missile) {
		return !missile.bullet;
		});
}
