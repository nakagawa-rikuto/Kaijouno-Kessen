#pragma once

#include "Engine/DataInfo/BlendModeData.h"
#include "Math/Vector3.h"
#include <memory>

class Object3d;

/// 地面上の攻撃範囲表示とXZ平面の範囲判定をまとめる。
class BossDangerArea {
public:
	BossDangerArea();
	~BossDangerArea();

	void SetPosition(const Vector3& position);
	void SetRadius(float radius);
	void Draw(MiiEngine::BlendMode mode) const;
	bool Contains(const Vector3& position) const;
	const Vector3& GetPosition() const { return position_; }

private:
	std::unique_ptr<Object3d> object_;
	Vector3 position_{};
	float radius_ = 1.0f;
};
