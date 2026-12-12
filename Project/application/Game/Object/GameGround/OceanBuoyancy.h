#pragma once

///===Include===///
// エンジン
#include "Engine/DataInfo/CData.h"

class GroundOcean;

// 中心を原点とする箱で浮力を近似する。寸法はスケール適用後のワールド単位。
class OceanBuoyancy {
public:
	/// <summary>
	/// 並進速度を指定値に設定し、角速度をゼロに戻す。
	/// </summary>
	void ResetVelocity(const Vector3& linearVelocity = {});

	/// <summary>
	/// 箱の各点で水面を調べ、浮力と水の抵抗で位置・回転を更新する。
	/// </summary>
	void Update(MiiEngine::QuaternionTransform& transform, const GroundOcean& ocean, float deltaTime);

public: ///===Setter===///
	// 箱の半サイズと水に対する密度を検証し、浮力計算に使う形状を設定する。
	bool SetShape(const Vector3& halfSize, float relativeDensity);

private: ///===メンバ変数===///
	Vector3 halfSize_{1.0f, 0.5f, 1.0f};
	float relativeDensity_ = 0.55f; // 水を 1 とする物体の密度

	// ワールド座標で積分する並進速度と角速度
	Vector3 velocity_{};
	Vector3 angularVelocity_{};
};
