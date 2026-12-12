#pragma once
///===Include===///
// ゲーム
#include "application/Game/Entity/Enemy/BossEnemy/State/Base/BossState.h"
// C++ 標準ライブラリ
#include <vector>

///=====================================================///
/// ボスのミサイル攻撃状態
///=====================================================///
class BossMissileAttackState : public BossState {
public:
	/// <summary>
	/// ミサイルの着弾方向と発射順を決め、初回の発射とクールダウンを開始する。
	/// </summary>
	/// <param name="boss"></param>
	void Enter(BossEnemy* boss) override;

	/// <summary>
	/// 経過時刻に応じてミサイルを発射し、発射時間が終わったら移動に戻る。
	/// </summary>
	void Update() override;

	/// <summary>
	/// ミサイル発射ステートが保持するボスの参照を解除する。
	/// </summary>
	void Finalize() override;

private: ///===メンバ変数===///
	std::vector<float> shotAngles_;
	std::size_t shotsFired_ = 0;
	double elapsed_ = 0.0;
	double fireDuration_ = 0.0;

private: ///===メンバ関数===///
	/// <summary>
	/// 現在時刻までに発射予定のミサイルをプレイヤーの周辺へ向けて発射する。
	/// </summary>
	void FireDueMissiles();
};
