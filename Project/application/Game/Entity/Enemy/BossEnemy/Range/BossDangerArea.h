#pragma once
/// ===Include=== ///
#include "Math/Vector3.h"
#include <memory>

namespace MiiEngine {
	class ParticleGroup;
}

///=====================================================///
/// ボスの危険範囲を表すクラス
///=====================================================///
class BossDangerArea {
public:
	/// <summary>
	/// 危険範囲の位置・半径・表示状態を初期値にする。
	/// </summary>
	BossDangerArea() = default;

	/// <summary>
	/// 危険範囲の予告パーティクルを停止する。
	/// </summary>
	~BossDangerArea();

	/// <summary>
	/// 危険範囲の位置・半径・パーティクル参照をムーブ構築する。
	/// </summary>
	BossDangerArea(BossDangerArea&&) noexcept = default;

	/// <summary>
	/// 現在の予告を停止してから、別の危険範囲を引き継ぐ。
	/// </summary>
	BossDangerArea& operator=(BossDangerArea&& other) noexcept;

	/// <summary>
	/// 半径に合った大きさで危険範囲の予告を表示する。
	/// </summary>
	void Show();

	/// <summary>
	/// 予告パーティクルを停止して参照を解除する。
	/// </summary>
	void Hide();

public:/// ===Setter=== ///
	/// <summary>
	/// 危険範囲の中心を設定し、表示中の予告を移動させる。
	/// </summary>
	void SetPosition(const Vector3& position);

	/// <summary>
	/// 危険範囲の半径を 0 以上に丸めて設定する。
	/// </summary>
	void SetRadius(float radius);

	/// <summary>
	/// 指定位置が危険範囲の XZ 平面上の円内にあるか判定する。
	/// </summary>
	bool Contains(const Vector3& position) const;

public:/// ===Getter=== ///
	/// <summary>
	/// 危険範囲の中心のワールド座標を返す。
	/// </summary>
	const Vector3& GetPosition() const { return position_; }

private:
	// 地面に埋まらないように着弾予告を少し上に表示する。
	static constexpr Vector3 kParticleOffset_{ 0.0f, 0.05f, 0.0f };

	// ポジション
	Vector3 position_{};
	// 半径
	float radius_ = 1.0f;
	std::weak_ptr<MiiEngine::ParticleGroup> particle_;
};
