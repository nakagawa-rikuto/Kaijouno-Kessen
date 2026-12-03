#pragma once
#include "Math/Quaternion.h"
#include "Math/Vector3.h"

class Player;
namespace MiiEngine {
	class FollowCamera;
}

class GameClearAnimation {
public:
	void Initialize(const Player& player, MiiEngine::FollowCamera& camera);
	void Update();
	bool IsCompleted() const;

private:
	MiiEngine::FollowCamera* camera_ = nullptr;
	Vector3 focus_ = {};
	Quaternion startRotation_ = {};
	float startAngle_ = 0.0f;
	float frontAngle_ = 0.0f;
	float sweepAngle_ = 0.0f;
	float startRadius_ = 0.0f;
	float startHeight_ = 0.0f;
	float orbitDuration_ = 0.0f;
	float elapsed_ = 0.0f;
};
