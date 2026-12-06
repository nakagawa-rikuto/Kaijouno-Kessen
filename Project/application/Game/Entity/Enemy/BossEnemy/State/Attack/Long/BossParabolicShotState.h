#pragma once
#include "application/Game/Entity/Enemy/BossEnemy/Bullet/BossEnemyBullet.h"
#include "application/Game/Entity/Enemy/BossEnemy/Range/BossDangerArea.h"
#include "application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h"
#include <memory>

/// 地上戦の放物線攻撃を処理するステート
class BossParabolicShotState : public BossState {
public:
	/// <summary>
	/// ロックオンと着弾予告の設定を読み込み、発射する弾を用意する。
	/// </summary>
	void Enter(BossEnemy* enemy) override;

	/// <summary>
	/// ロックオン・飛行・終了のフェーズに応じた処理を実行する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 弾と着弾予告を片付け、放物線攻撃のクールダウンを設定する。
	/// </summary>
	void Finalize() override;

private:
	enum class Phase {
		LockOn,
		Flying,
		Finished
	};
	Phase phase_ = Phase::LockOn;

	std::unique_ptr<BossEnemyBullet> bullet_;
	BossDangerArea warningArea_;
	Vector3 launchPosition_{};
	float lockOnTime_ = 0.0f;
	float flightTime_ = 0.0f;
	float landingTime_ = 0.0f;
	float flightDuration_ = 0.0f;
	float gravity_ = 0.0f;
	bool stopOnLanding_ = true;

	/// <summary>
	/// プレイヤーの足元へ予告範囲とボスの向きを合わせ、ロックオン完了時に発射する。
	/// </summary>
	void UpdateLockOn();

	/// <summary>
	/// 発射点と着弾点から、放物線の飛行時間と着地条件を決める。
	/// </summary>
	void StartFlight(const Vector3& position);

	/// <summary>
	/// 放物線上の弾の位置を更新し、着水の演出と飛行終了を処理する。
	/// </summary>
	void UpdateFlying();
};
