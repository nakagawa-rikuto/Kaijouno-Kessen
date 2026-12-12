#pragma once

///===Include===///
// ゲーム
#include "application/Game/Entity/Enemy/BossEnemy/Component/BossComponent.h"
#include "application/Game/Entity/Enemy/BossEnemy/Range/BossDangerArea.h"
#include "application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h"
// C++ 標準ライブラリ
#include <deque>
#include <random>

class BossDangerAreaAttackState : public BossState {
public:
	/// <summary>
	/// 地上戦への移行攻撃を開始し、範囲予告の設定を有効な値に補正する。
	/// </summary>
	void Enter(BossEnemy* boss) override;

	/// <summary>
	/// 高度を戻しながら範囲攻撃を配置・発動し、全範囲を処理したらダイブへ移る。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 残っている危険範囲と予告を解放し、ステートを終了する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ変数===///
	// ===危険範囲=== ///
	struct PendingArea {
		BossDangerArea area;
		double impactTime;
	};

	static constexpr int kAreaCount = 20;
	BossComponent::DangerAreaAttackComponent component_{};
	std::deque<PendingArea> areas_;
	std::mt19937 random_{std::random_device{}()};
	double elapsed_ = 0.0;
	int placedCount_ = 0;

private: ///===メンバ関数===///

	/// <summary>
	/// プレイヤー周辺の地点を選んで危険範囲を表示し、爆発時刻を記録する。
	/// </summary>
	void PlaceArea();

	/// <summary>
	/// 爆発予定時刻に達した危険範囲を処理し、命中数をまとめて適用する。
	/// </summary>
	void ResolveDueAreas();
};
