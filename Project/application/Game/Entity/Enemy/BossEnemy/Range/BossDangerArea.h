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
	BossDangerArea() = default;
	~BossDangerArea();
	BossDangerArea(BossDangerArea&&) noexcept = default;
	BossDangerArea& operator=(BossDangerArea&& other) noexcept;

	void Show();
	void Hide();

public:/// ===Setter=== ///
	// ポジションの設定
	void SetPosition(const Vector3& position);
	// 半径の設定
	void SetRadius(float radius);
	// 範囲内に含まれるかどうかの判定
	bool Contains(const Vector3& position) const;

public:/// ===Getter=== ///
	// ポジションの取得
	const Vector3& GetPosition() const { return position_; }

private:
	// ポジション
	Vector3 position_{};
	// 半径
	float radius_ = 1.0f;
	std::weak_ptr<MiiEngine::ParticleGroup> particle_;
};
