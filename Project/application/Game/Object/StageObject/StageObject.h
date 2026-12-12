#pragma once
///===Include===///
// ゲーム
#include "application/Game/Object/GameObject/GameObject.h"
#include "application/Game/Object/GameGround/OceanBuoyancy.h"
// C++
#include <string>
#include <memory>
#include <optional>

///=====================================================///
/// StageObject
///=====================================================///
class StageObject : public GameObject<MiiEngine::OBBCollider> {
public:
	/// <summary>
	/// コンストラクタ。
	/// </summary>
	StageObject() = default;
	/// <summary>
	/// デストラクタ
	/// </summary>
	~StageObject();

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="modelName">初期化に使用するモデルの名前。</param>
	void GameInit(const std::string& modelName);

	/// <summary>
	/// 初期化処理
	/// </summary>
	void Initialize() override;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update() override;
	/// <summary>
	/// 浮力計算に使う形状と比重を設定する。
	/// </summary>
	void EnableBuoyancy(const Vector3& halfSize, float relativeDensity);
	/// <summary>
	/// 海面の状態と経過時間に応じて浮力を反映する。
	/// </summary>
	void UpdateBuoyancy(const GroundOcean& ocean, float deltaTime);

	/// <summary>
	/// 描画処理
	/// </summary>
	/// <param name="mode">描画に使用するブレンドモードを指定します。</param>
	void Draw(MiiEngine::BlendMode mode) override;

public: /// ===OnCollision=== ///
	/// <summary>
	/// 他のコライダーとの衝突が発生したときに呼び出されるオーバーライドされたハンドラ。
	/// </summary>
	/// <param name="collider">衝突した相手の Collider へのポインタ。衝突の詳細を問い合わせしたり、衝突応答を処理するために使用される。</param>
	void OnCollision(MiiEngine::Collider* collider) override;

private: ///===メンバ変数===///
	std::optional<OceanBuoyancy> buoyancy_;
};

