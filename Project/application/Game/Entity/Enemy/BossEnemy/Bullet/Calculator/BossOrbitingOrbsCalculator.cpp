///===Include===///
// 対応するヘッダー
#include "BossOrbitingOrbsCalculator.h"
// C++
#include <cassert>
#include <cmath>
#include <algorithm>
#include <numbers>
// Math
#include <Math/sMath.h>

///-------------------------------------------///
/// 弾数と周回の設定を読み込み、弾同士の角度と位置の格納先を用意する
///-------------------------------------------///
void BossOrbitingOrbsCalculator::Initialize(const BossComponent::OrbitingAttackComponent& component) {
	// コンポーネントの取得
	component_ = component;
	component_.bulletCount = (std::max)(component_.bulletCount, 0);

	kDegToRad = Math::Pi() / 180.0f;

	// 弾数に応じたオフセット角度（ラジアン）の計算
	if (component_.bulletCount > 0) {
		const float kTwoPi = Math::Pi() * 2.0f;
		orbSpacingRad_ = kTwoPi / static_cast<float>(component_.bulletCount);
	}

	// 弾の情報ベクターをコンポーネントの弾数に合わせてリサイズ
	state_.bullets.resize(component_.bulletCount);
}

///-------------------------------------------///
/// 周回時間と弾の位置を更新し、寿命が尽きたら周回を終了する
///-------------------------------------------///
void BossOrbitingOrbsCalculator::Update(const Vector3& bossPosition, float deltaTime) {
	// 非アクティブ時は何もしない
	if (phase_ == Phase::Idle || phase_ == Phase::Finished) return;

	// 周回の経過時間と残りの寿命を進める。
	state_.orbitTimer += deltaTime;
	state_.lifeTimer -= deltaTime;

	// 各弾の位置・方向の計算
	for (int i = 0; i < component_.bulletCount; ++i) {
		// 公転角度の計算
		const float angleRad = CalcOrbitAngleRad(i);

		// 現在位置の計算
		Vector3 currentPos = CalcOrbitPosition(bossPosition, angleRad);

		// 次フレームの向きの計算
		Vector3 dir = CalcOrbitDirection(bossPosition, currentPos, angleRad, deltaTime);

		state_.bullets[i].position = currentPos;
	}

	// 寿命に達したら周回を終了済みにする。
	if (state_.lifeTimer <= 0.0f) {
		phase_ = Phase::Finished;
	}
}

///-------------------------------------------///
/// 指定位置を中心に弾を並べ、周回を開始する
///-------------------------------------------///
void BossOrbitingOrbsCalculator::StartAttack(const Vector3& centerPosition) {
	// 周回時間をリセットし、弾の寿命を設定して周回状態に入る。
	state_.orbitTimer = 0.0f;
	state_.lifeTimer = component_.lifeTime;
	phase_ = Phase::Orbiting;

	// 弾の初期位置を計算して配置
	for (int i = 0; i < component_.bulletCount; ++i) {
		float angleRad = CalcOrbitAngleRad(i);
		state_.bullets[i].position = CalcOrbitPosition(centerPosition, angleRad);
	}
}

///-------------------------------------------///
/// 経過時間と弾の間隔から、指定した弾の周回角をラジアンで求める
///-------------------------------------------///
float BossOrbitingOrbsCalculator::CalcOrbitAngleRad(int index) const {
	// 全弾共通の基準角
	float baseAngle = state_.orbitTimer * component_.orbitSpeed;

	// 弾ごとの等間隔オフセット
	float evenSpacing = static_cast<float>(index) * orbSpacingRad_;

	// 全体の初期スタート角
	float initialAngle = component_.initialAngle * kDegToRad;

	// 最終的な角度
	return baseAngle + evenSpacing + initialAngle;
}

///-------------------------------------------///
/// 中心座標と周回角から弾のワールド座標を求める
///-------------------------------------------///
Vector3 BossOrbitingOrbsCalculator::CalcOrbitPosition(const Vector3& center, float angleRad) const {
	return Vector3{
		center.x + component_.orbitRadius * std::cos(angleRad),
		center.y + component_.orbitHeight,
		center.z + component_.orbitRadius * std::sin(angleRad)
	};
}

///-------------------------------------------///
/// 現在と次の周回座標の差を正規化して進行方向を求める
///-------------------------------------------///
Vector3 BossOrbitingOrbsCalculator::CalcOrbitDirection(
	const Vector3& center,
	const Vector3& currentPos,
	float angleRad,
	float deltaTime) const {
	// 次フレームの角度と位置
	float nextAngleRad = angleRad + component_.orbitSpeed * deltaTime;
	Vector3 nextPos = CalcOrbitPosition(center, nextAngleRad);

	// 差分ベクトル
	Vector3 dir = {
		nextPos.x - currentPos.x,
		nextPos.y - currentPos.y,
		nextPos.z - currentPos.z
	};

	// 正規化
	dir = Normalize(dir);

	return dir;
}
