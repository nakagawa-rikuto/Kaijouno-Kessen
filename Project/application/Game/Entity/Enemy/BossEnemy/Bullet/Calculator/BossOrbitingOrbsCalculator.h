#pragma once
/// ===Include=== ///
// Math
#include "Math/Vector3.h"
#include "../../Component/BossComponent.h"
// C++
#include <vector>

///=====================================================///
/// BossOrbitingOrbsCalculator
/// BossEnemyの周回する弾の位置と向きを計算するクラス
///=====================================================///
class BossOrbitingOrbsCalculator {
public:
	/// ===Bullet情報=== ///
	struct BulletInfo {
		Vector3 position{};   // ワールド座標
	};

public:
	/// <summary>
	/// 周回計算の状態を初期化前の値にする。
	/// </summary>
	BossOrbitingOrbsCalculator() = default;

	/// <summary>
	/// 周回計算で保持していた弾の位置情報を解放する。
	/// </summary>
	~BossOrbitingOrbsCalculator() = default;

	/// <summary>
	/// 弾数と周回の設定を読み込み、弾同士の角度と位置の格納先を用意する。
	/// </summary>
	/// <param name="component">軌道攻撃コンポーネント</param>
	void Initialize(const BossComponent::OrbitingAttackComponent& component);

	/// <summary>
	/// 周回時間と弾の位置を更新し、寿命が尽きたら周回を終了する。
	/// </summary>
	/// <param name="deltaTime">デルタタイム</param>
	void Update(const Vector3& bossPosition, float deltaTime);

	/// <summary>
	/// 指定位置を中心に弾を並べ、周回を開始する。
	/// </summary>
	void StartAttack(const Vector3& centerPosition);

public: /// ===Getter=== ///
	/// <summary>
	/// 弾が周回中かを返す。
	/// </summary>
	bool IsActive() const { return phase_ == Phase::Orbiting; }

	/// <summary>
	/// 各周回弾の位置情報への参照を返す。
	/// </summary>
	const std::vector<BulletInfo>& GetBulletInfo() const { return state_.bullets; }

private:
	/// ===フェーズ=== ///
	enum class Phase {
		Idle,       // 非アクティブ（待機）
		Orbiting,   // 公転中（生存タイマーが尽きるまで）
		Finished,   // 攻撃終了
	};
	Phase phase_ = Phase::Idle; // 現在のフェーズ

	/// ===状態=== ///
	struct State {
		float orbitTimer = 0.0f; // 公転中の経過時間
		float lifeTimer = 0.0f;  // 公転の生存時間
		std::vector<BulletInfo> bullets;
	};
	State state_{};
	BossComponent::OrbitingAttackComponent component_{};

	// 弾ごとの角度のオフセット
	float orbSpacingRad_ = 0.0f;
	// 角度計算用
	float kDegToRad = 0.0f;

private:
	/// <summary>
	/// 経過時間と弾の間隔から、指定した弾の周回角をラジアンで求める。
	/// </summary>
	/// <param name="index">弾のインデックス</param>
	float CalcOrbitAngleRad(int index) const;

	/// <summary>
	/// 中心座標と周回角から弾のワールド座標を求める。
	/// </summary>
	/// <param name="center">公転中心の座標</param>
	/// <param name="angleRad">現在の公転角度（ラジアン）</param>
	Vector3 CalcOrbitPosition(const Vector3& center, float angleRad) const;

	/// <summary>
	/// 現在と次の周回座標の差を正規化して進行方向を求める。
	/// </summary>
	/// <param name="center">公転中心の座標</param>
	/// <param name="currentPos">現在の弾の座標</param>
	/// <param name="angleRad">現在の公転角度（ラジアン）</param>
	/// <param name="deltaTime">前フレームからの経過時間（秒）</param>
	Vector3 CalcOrbitDirection(const Vector3& center, const Vector3& currentPos, float angleRad, float deltaTime) const;
};
