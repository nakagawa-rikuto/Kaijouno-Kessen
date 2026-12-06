#pragma once
/// ===Include=== ///
// OBB
#include "Engine/Collider/OBBCollider.h"
// AttackData
#include <Engine/System/Editor/Attack/Data/AttackData.h>
#include "Engine/DataInfo/LineObjectData.h"

/// ===前方宣言=== ///
namespace MiiEngine {
	class ParticleGroup;
}
class Player;

///=====================================================///
/// PlayerWeapon
///=====================================================///
class PlayerWeapon : public MiiEngine::OBBCollider {
public:
	/// <summary>
	/// 武器の状態を初期化前の値にする。
	/// </summary>
	PlayerWeapon() = default;

	/// <summary>
	/// 武器のモデルと保持しているリソースを解放する。
	/// </summary>
	~PlayerWeapon() override;

	/// <summary>
	/// モデルと OBB を作り、攻撃が始まるまで非アクティブにする。
	/// </summary>
	void Initialize() override;

	/// <summary>
	/// 攻撃時間とベジェ曲線上の武器位置、軌跡と当たり判定を更新する。
	/// </summary>
	void Update() override;

	/// <summary>
	/// 攻撃中に武器モデルを描画する。
	/// </summary>
	/// <param name="mode">描画に使用するブレンドモード。</param>
	void Draw(MiiEngine::BlendMode mode) override;

	/// <summary>
	/// 武器の攻撃情報と軌道の制御点を ImGui に表示する。
	/// </summary>
	void Information() override;

	/// <summary>
	/// 武器モデルをプレイヤーのモデルに親子付けする。
	/// </summary>
	/// <param name="parent">親となる Player オブジェクトへのポインタ。子をこの親に関連付けます。</param>
	void SetUpParent(Player* parent);

	/// <summary>
	/// アニメーションに追従する攻撃を始め、武器モデルの向きを合わせる。
	/// </summary>
	void BeginAnimationAttack();

	/// <summary>
	/// 武器ボーンに追従する OBB を更新し、アニメーション時刻で当たり判定を切り替える。
	/// </summary>
	void UpdateAnimationAttack(float animationTime, float animationProgress, bool animationFinished);

	/// <summary>
	/// 武器の攻撃と当たり判定、軌跡パーティクルを停止する。
	/// </summary>
	void EndAttack();

	/// <summary>
	/// 制御点と攻撃時間を設定し、ベジェ曲線に沿う攻撃を開始する。
	/// </summary>
	/// <param name="trajectoryPoints">ベジェ曲線の制御点リスト</param>
	/// <param name="duration">攻撃にかける時間（秒）</param>
	void StartAttack(
		const std::vector<MiiEngine::BezierControlPointData>& trajectoryPoints,
		float duration
	);

public: /// ===衝突=== ///
	/// <summary>
	/// 有効な武器が敵に接触したときに命中フラグを立てる。
	/// </summary>
	/// <param name="collider">衝突した相手の Collider オブジェクトを指すポインター。</param>
	void OnCollision(MiiEngine::Collider* collider) override;

public: /// ===Getter=== ///
	/// <summary>
	/// 武器の攻撃が進行中かを返す。
	/// </summary>
	bool GetIsAttack() const { return attackInfo_.isAttacking; }

	/// <summary>
	/// 武器の攻撃進行率を返す。
	/// </summary>
	float GetAttackProgress() const { return attackInfo_.progress; }

private:
	/// <summary>
	/// 武器の有効状態に合わせてコライダーの登録を切り替える。
	/// </summary>
	void SetActive(bool flag);

	// Player
	Player* player_ = nullptr;

	// Particle
	MiiEngine::ParticleGroup* attackParticle_ = nullptr;

	/// ===基本情報=== ///
	struct BaseInfo {
		bool isActive = false;					 // アクティブフラグ
		float deltaTime = 0.0f;					 // デルタタイム
	};
	BaseInfo baseInfo_;

	/// ===攻撃情報=== ///
	struct AttackInfo {
		bool isAttacking = false;      // 攻撃中フラグ
		bool hasHit = false;            // ヒット済みフラグ

		float timer = 0.0f;             // 攻撃タイマー
		float duration = 0.0f;          // 攻撃の持続時間
		float progress = 0.0f;          // 攻撃の進行度（0.0～1.0）

		// ベジェ曲線の制御点
		std::vector<MiiEngine::BezierControlPointData> trajectoryPoints;
	};
	AttackInfo attackInfo_;

private:
	/// <summary>
	/// 制御点の数に応じてベジェ曲線上の位置を計算する。
	/// </summary>
	/// <param name="controlPoints">制御点のリスト</param>
	/// <param name="t">進行度（0.0～1.0）</param>
	/// <returns>ベジェ曲線上の位置</returns>
	Vector3 CalculateBezierPoint(const std::vector<MiiEngine::BezierControlPointData>& controlPoints, float t);

	/// <summary>
	/// 制御点のクォータニオンを球面補間して軌道上の回転を求める。
	/// </summary>
	/// <param name="controlPoints">制御点のリスト</param>
	/// <param name="t">進行度（0.0～1.0）</param>
	/// <returns>ベジェ曲線上の回転</returns>
	Quaternion CalculateBezierRotation(const std::vector<MiiEngine::BezierControlPointData>& controlPoints, float t);

	/// <summary>
	/// イージングを適用した攻撃進行率から武器の位置と回転を更新する。
	/// </summary>
	void UpdateBezierTrajectory();
};
