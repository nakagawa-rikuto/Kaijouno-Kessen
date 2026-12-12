#pragma once
///===Include===///
// 数学
#include "Math/Quaternion.h"
#include "Math/Vector3.h"

class Player;
namespace MiiEngine {
	class FollowCamera;
}

class GameClearAnimation {
public:
	/// <summary>
	/// クリア演出用のカメラを設定し、現在の視点からプレイヤーの正面へ戻る周回経路を求める。
	/// </summary>
	void Initialize(const Player& player, MiiEngine::FollowCamera& camera);

	/// <summary>
	/// 周回の進行に合わせてカメラの位置を求め、プレイヤーへ向くよう回転を補間する。
	/// </summary>
	void Update();

public: ///===Getter===///
	// カメラの周回と正面での待機時間が終わったかを返す。
	bool IsCompleted() const;

private: ///===メンバ変数===///
	// プレイヤーの周囲を回る速度と、正面での停止時間
	static constexpr float kSecondsPerTurn_ = 3.0f;
	static constexpr float kFrontHoldSeconds_ = 0.75f;

	// 注視点とカメラの補間に使う設定
	static constexpr float kLookBlendSeconds_ = 0.5f;
	static constexpr float kFocusHeight_ = 1.25f;
	static constexpr float kCameraRadius_ = 16.0f;
	static constexpr float kCameraHeight_ = 1.5f;
	static constexpr float kMinCameraHeight_ = 0.5f;

	// 演出を適用するカメラとプレイヤー上の注視点
	MiiEngine::FollowCamera* camera_ = nullptr;
	Vector3 focus_ = {};

	// 周回開始時の姿勢・位置と到達角度
	Quaternion startRotation_ = {};
	float startAngle_ = 0.0f;
	float frontAngle_ = 0.0f;
	float sweepAngle_ = 0.0f;
	float startRadius_ = 0.0f;
	float startHeight_ = 0.0f;

	// 周回の所要時間と演出の経過時間
	float orbitDuration_ = 0.0f;
	float elapsed_ = 0.0f;
};
