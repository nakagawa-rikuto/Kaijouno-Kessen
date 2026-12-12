#pragma once
///===Include===///
// 数学
#include "Math/Vector3.h"
// C++ 標準ライブラリ
#include <array>
#include <memory>

namespace MiiEngine {
	class ParticleGroup;
}

class MovementArea {
public:
	/// <summary>
	/// 四辺の境界パーティクルを停止する。
	/// </summary>
	~MovementArea();

	/// <summary>
	/// 指定した地面の高さに合わせて移動エリアの四辺に境界パーティクルを発生させる。
	/// </summary>
	void InitializeBoundary(float groundHeight);

	/// <summary>
	/// プレイヤーとの距離に応じて各辺の境界パーティクルの透明度を更新する。
	/// </summary>
	void UpdateBoundary(const Vector3& playerPosition);

	/// <summary>
	/// 位置を移動エリア内に収め、境界から外へ向かう速度成分を止める。
	/// </summary>
	void Constrain(Vector3& position, Vector3& velocity) const;

private: ///===メンバ変数===///
	// 境界パーティクルのアセットと表示高さ
	static constexpr char kBoundaryParticle_[] = "MovementBoundary";
	static constexpr float kBoundaryBaseOffset_ = 0.15f;
	static constexpr float kBoundaryHeight_ = 14.0f;

	// プレイヤーとの距離に応じた境界の強調表示
	static constexpr float kHighlightDistance_ = 30.0f;
	static constexpr float kFarAlpha_ = 0.24f;
	static constexpr float kNearAlpha_ = 0.82f;

	struct BoundarySide {
		float coordinate = 0.0f;
		bool alongX = false;
		std::weak_ptr<MiiEngine::ParticleGroup> particle;
	};

	// 移動範囲を表す直方体
	Vector3 center_{ 0.0f, 0.0f, 0.0f };
	Vector3 halfSize_{ 200.0f, 100.0f, 200.0f };

	// XZ 平面上の四辺に配置する境界パーティクル
	std::array<BoundarySide, 4> sides_;

private: ///===メンバ関数===///

	/// <summary>
	/// 指定された軸の位置を上下限に収め、境界から外向きの速度をゼロにする。
	/// </summary>
	static void ConstrainAxis(float minimum, float maximum, float& position, float& velocity);
};
