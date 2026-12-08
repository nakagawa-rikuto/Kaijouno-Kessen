#pragma once

#include "Engine/DataInfo/CData.h"

class GroundOcean;

// 中心を原点とする箱で浮力を近似する。寸法はスケール適用後のワールド単位。
class OceanBuoyancy {
public:
	bool SetShape(const Vector3& halfSize, float relativeDensity);
	void ResetVelocity(const Vector3& linearVelocity = {});
	void Update(MiiEngine::QuaternionTransform& transform, const GroundOcean& ocean, float deltaTime);

private:
	Vector3 halfSize_{1.0f, 0.5f, 1.0f};
	float relativeDensity_ = 0.55f; // 水を 1 とする物体の密度
	Vector3 velocity_{};
	Vector3 angularVelocity_{};
};
