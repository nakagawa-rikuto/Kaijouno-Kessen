#pragma once
///===Include===///
// エンジン
#include "Engine/DataInfo/BlendModeData.h"
/// ===前方宣言=== ///
class BossEnemy;

///=====================================================///
/// ボスのベースステート
/// 移動は決めていない、攻撃はジャンプ攻撃と回りながら進む処理、遠距離攻撃のモブを出しす
///=====================================================///
class BossState {
public:
	/// <summary>
	/// 派生ステートを基底クラスのポインターから破棄できるようにする。
	/// </summary>
	virtual ~BossState() = default;

	/// <summary>
	/// ステートの開始時に、ボスの参照と行動に必要な値を設定する。
	/// </summary>
	/// <param name="boss">Bossのポインター</param>
	virtual void Enter(BossEnemy* boss) = 0;

	/// <summary>
	/// 現在の行動をフレームごとに進める。
	/// </summary>
	virtual void Update() = 0;

	/// <summary>
	/// 派生ステートで追加の描画が必要な場合に使う空実装。
	/// </summary>
	virtual void Draw(MiiEngine::BlendMode) {}

	/// <summary>
	/// 現在のステートが保持するボスの参照を解除する。
	/// </summary>
	virtual void Finalize();

	/// <summary>
	/// ボスとプレイヤーのワールド座標間の距離を求める。
	/// </summary>
	float CalcDistToPlayer() const;

protected: ///===メンバ変数===///
	// Bossのポインター
	BossEnemy* boss_ = nullptr;
};
