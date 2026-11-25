#include "BossBulletManager.h"
// Component
#include "application/Game/Entity/Enemy/BossEnemy/Component/BossComponent.h"
#include "application/Game/Entity/Player/Player.h"
#include "application/Game/Object/GameGround/GroundOcean.h"
#include "Math/sMath.h"
// C++
#include <algorithm>
#include <cmath>
#include <random>

///-------------------------------------------///
/// デストラクタ
///-------------------------------------------///
BossBulletManager::~BossBulletManager() {
	// Orbiting弾の解放
	for (auto& b : orbitingBullets_) {
		b.reset();
	}
	// ParabolicShot弾の解放
	parabolicBullets_.clear();
}

///-------------------------------------------/// 
/// Getter
///-------------------------------------------///
Vector3 BossBulletManager::GetParabolicBulletPosition() const {
	if (!parabolicBullets_.empty() && parabolicBullets_.back()->GetIsAlive()) {
		// 末尾の弾の位置を取得
		return parabolicBullets_.back()->GetTransform().translate;
	}
	return Vector3{ 0.0f, 0.0f, 0.0f }; // デフォルト位置
}

///-------------------------------------------///
/// 初期化処理
///-------------------------------------------///
void BossBulletManager::Initialize(const BossComponent::OrbitingAttackComponent& component) {
	// コンポーネントから値を取得
	orbitInfo_.bulletCount = component.bulletCount;
	orbitInfo_.lifeTime = component.lifeTime;
	orbitInfo_.orbitSpeed = component.orbitSpeed;

	// 途中で再確保が発生しないようにメモリを予約
	orbitingBullets_.reserve(orbitInfo_.bulletCount);

	// Orbiting弾のインスタンスを生成
	for (int i = 0; i < orbitInfo_.bulletCount; ++i) {
		orbitingBullets_.push_back(std::make_unique<BossEnemyBullet>());
		orbitingBullets_.back()->Initialize();
	}

	// OrbitBulletの位置と向きを計算するクラスを生成
	orbitCalculator_ = std::make_unique<BossOrbitingOrbsCalculator>();
	orbitCalculator_->Initialize(component);
}

///-------------------------------------------///
/// 更新処理
///-------------------------------------------///
void BossBulletManager::Update(const Vector3& bossPosition, Player& player, GroundOcean& ground, float deltaTime) {
	// Orbiting弾の更新
	UpdateOrbitingBullets(bossPosition, deltaTime);
	// ParabolicShot弾の更新
	UpdateParabolicBullets(deltaTime);
	UpdateMissiles(player, ground, deltaTime);
}

///-------------------------------------------///
/// 描画処理
///-------------------------------------------///
void BossBulletManager::Draw() {}

///-------------------------------------------/// 
/// ミサイル弾を生成する
///-------------------------------------------///
void BossBulletManager::SpawnMissiles(const MiiEngine::QuaternionTransform& bossTransform, const Vector3& target, const BossComponent::MissileAttackComponent& component) {
	// ミサイル弾の数と飛行時間を制限
	const int count = std::clamp(component.bulletCount, 0, 16);
	if (count == 0) return;
	const float duration = (std::max)(component.flightDuration, 0.1f);
	const float impactRadius = (std::max)(component.impactRadius, 0.0f);
	const float fullTurn = 2.0f * Math::Pi();
	const float angleStep = fullTurn / static_cast<float>(count);
	float spreadRadius = 0.0f;
	if (count > 1) {
		// 隣り合う危険エリアの間に隙間ができるまで、着弾点の円を広げる。
		const float minimumRadius = (impactRadius + 0.5f) / std::sin(angleStep * 0.5f);
		spreadRadius = (std::max)(component.landingSpreadRadius, minimumRadius);
	}
	std::mt19937 random{ std::random_device{}() };
	std::uniform_real_distribution<float> pathVariation(-1.0f, 1.0f);
	const float startAngle = std::uniform_real_distribution<float>{ 0.0f, fullTurn }(random);

	// ミサイル弾の生成
	const Vector3 right = Math::RotateVector({ 1.0f, 0.0f, 0.0f }, bossTransform.rotate);
	for (int i = 0; i < count; ++i) {
		const float lane = static_cast<float>(i) - static_cast<float>(count - 1) * 0.5f;
		const float angle = startAngle + angleStep * static_cast<float>(i);
		auto& missile = missiles_.emplace_back();
		missile.targetOffset = { spreadRadius * std::cos(angle), 0.0f, spreadRadius * std::sin(angle) };
		missile.target = target + missile.targetOffset;
		missile.start = bossTransform.translate + Math::RotateVector({ lane * 2.0f, 4.0f, -7.5f }, bossTransform.rotate);
		// 最初は背中側に抜け、その後は弾ごとに異なる高さと横幅で旋回する。
		missile.launchControl = missile.start + Math::RotateVector(
			{ lane * 4.0f, 12.0f + pathVariation(random) * 4.0f, -14.0f }, bossTransform.rotate);
		missile.turnControl = Math::Lerp(missile.start, missile.target, 0.55f)
			+ right * (lane * 7.0f + pathVariation(random) * 12.0f)
			+ Vector3{ 0.0f, 24.0f + pathVariation(random) * 8.0f, 0.0f };
		missile.flightDuration = duration * (1.0f + pathVariation(random) * 0.12f);
		missile.targetTrackingDuration = duration * 0.65f;
		missile.impactArea.SetRadius(impactRadius);
		missile.impactTimeRemaining = (std::max)(0.0f, component.impactDuration);

		// 飛行中は既存の弾と軌跡を使い、ダメージは着弾エリアで判定する。
		missile.bullet = std::make_unique<BossEnemyBullet>();
		missile.bullet->Initialize(false);
		missile.bullet->Create(missile.start, missile.flightDuration);
	}
}

///-------------------------------------------/// 
/// ミサイル弾を削除する
///-------------------------------------------///
void BossBulletManager::ClearMissiles() {
	// ミサイル弾の解放
	missiles_.clear();
}

///-------------------------------------------///
/// Orbiting弾を生成（再利用）する
///-------------------------------------------///
void BossBulletManager::SpawnOrbitingBullets(const Vector3& position) {

	// 攻撃開始
	orbitCalculator_->StartAttack(position);

	// 計算情報の取得
	const auto& bulletInfos = orbitCalculator_->GetBulletInfo();

	// 取得した情報に基づいて実体の弾を生成する
	orbitingBullets_.clear();
	for (const auto& info : bulletInfos) {
		auto bullet = std::make_unique<BossEnemyBullet>();
		bullet->Initialize();
		bullet->Create(info.position, orbitInfo_.lifeTime);
		orbitingBullets_.push_back(std::move(bullet));
	}

	// アクティブ状態にする
	isOrbitingActive_ = true;
}

///-------------------------------------------/// 
/// Orbiting弾を停止する
///-------------------------------------------///
void BossBulletManager::StopOrbitingBullets() {
	for (auto& b : orbitingBullets_) {
		if (b && b->GetIsAlive()) {
			b->SetAlive(false);
		}
	}
	// アクティブ状態を解除
	isOrbitingActive_ = false;
}

///-------------------------------------------///
/// ParabolicShot弾を生成
///-------------------------------------------///
void BossBulletManager::SpawnParabolicBullets(const Vector3& position, float lifetime) {
	// 新しい弾を生成して初期化・配置
	auto bullet = std::make_unique<BossEnemyBullet>();
	bullet->Initialize();
	bullet->Create(position, lifetime);
	// リストに追加
	parabolicBullets_.push_back(std::move(bullet));
}

///-------------------------------------------///
/// 末尾のParabolicShot弾の速度ベクトルを設定する
///-------------------------------------------///
void BossBulletManager::SetParabolicVelocity(const Vector3& velocity) {
	if (!parabolicBullets_.empty()) {
		parabolicBullets_.back()->SetVelocity(velocity);
	}
}

///-------------------------------------------///
/// 末尾のParabolicShot弾を非アクティブにする
///-------------------------------------------///
void BossBulletManager::KillLatestParabolicBullets() {
	if (!parabolicBullets_.empty()) {
		parabolicBullets_.back()->SetAlive(false);
	}
}

///-------------------------------------------///
/// Orbiting弾の更新処理
///-------------------------------------------///
void BossBulletManager::UpdateOrbitingBullets(const Vector3& bossPosition, float deltaTime) {
	// アクティブ状態のときのみ更新
	if (isOrbitingActive_) {
		// OrbitBulletの位置と向きを計算
		orbitCalculator_->Update(bossPosition, deltaTime);

		// 計算情報の取得
		const auto& bulletInfos = orbitCalculator_->GetBulletInfo();

		// ループ回数の設定
		size_t updateCount = (std::min)(orbitingBullets_.size(), bulletInfos.size());

		for (size_t i = 0; i < updateCount; ++i) {
			auto& b = orbitingBullets_[i];
			const auto& info = bulletInfos[i];
			// bulletが存在していたら
			if (b && b->GetIsAlive()) {
				b->SetTranslate(info.position);
				b->Update();
			}
		}
	}
}

///-------------------------------------------///
/// ParabolicShot弾の更新処理・削除処理
///-------------------------------------------///
void BossBulletManager::UpdateParabolicBullets(float deltaTime) {

	deltaTime;

	// 生存中の弾を更新
	for (auto& b : parabolicBullets_) {
		if (b && b->GetIsAlive()) {
			b->Update();
		}
	}

	// 非アクティブになった弾を削除
	parabolicBullets_.erase(
		std::remove_if(parabolicBullets_.begin(), parabolicBullets_.end(),
			[](const std::unique_ptr<BossEnemyBullet>& b) { return !b->GetIsAlive();}),
		parabolicBullets_.end());
}


///-------------------------------------------/// 
/// ミサイル弾の更新処理
///-------------------------------------------///
void BossBulletManager::UpdateMissiles(Player& player, GroundOcean& ground, float deltaTime) {
	const Vector3 playerPosition = player.GetTransform().translate;
	const Vector3 groundTarget{ playerPosition.x, player.GetGroundYPos(), playerPosition.z };
	for (auto& missile : missiles_) {
		if (missile.bullet) {
			// 一斉射撃の全弾が同じフレームのPlayer位置を基準に着地点を固定する。
			if (missile.elapsed < missile.targetTrackingDuration) {
				missile.target = groundTarget + missile.targetOffset;
			}
			missile.elapsed += deltaTime;
			const float t = (std::min)(missile.elapsed / missile.flightDuration, 1.0f);
			const Vector3 a = Math::Lerp(missile.start, missile.launchControl, t);
			const Vector3 b = Math::Lerp(missile.launchControl, missile.turnControl, t);
			const Vector3 c = Math::Lerp(missile.turnControl, missile.target, t);
			const Vector3 position = Math::Lerp(Math::Lerp(a, b, t), Math::Lerp(b, c, t), t);
			missile.bullet->SetTranslate(position);
			missile.bullet->Update();
			if (t < 1.0f) {
				continue;
			}
			missile.bullet.reset();
			missile.impactArea.SetPosition(position);
			ground.AddRipple(position, 1.5f, 0.5f);
		} else {
			missile.impactTimeRemaining -= deltaTime;
			if (missile.impactTimeRemaining <= 0.0f) {
				continue;
			}
		}

		if (!missile.hasDamagedPlayer && missile.impactArea.Contains(playerPosition)) {
			missile.hasDamagedPlayer = player.ReceiveDamage(1, missile.impactArea.GetPosition());
		}
	}
	std::erase_if(missiles_, [](const Missile& missile) {
		return !missile.bullet && missile.impactTimeRemaining <= 0.0f;
		});
}
