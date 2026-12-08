#pragma once
#include "Math/Vector3.h"
#include <array>
#include <memory>

namespace MiiEngine {
	class ParticleGroup;
}

class MovementArea {
public:
	~MovementArea();

	void InitializeBoundary(float groundHeight);
	void UpdateBoundary(const Vector3& playerPosition);
	void Constrain(Vector3& position, Vector3& velocity) const;

private:
	struct BoundarySide {
		float coordinate = 0.0f;
		bool alongX = false;
		std::weak_ptr<MiiEngine::ParticleGroup> particle;
	};

	Vector3 center_{ 0.0f, 0.0f, 0.0f };
	Vector3 halfSize_{ 200.0f, 100.0f, 200.0f };
	std::array<BoundarySide, 4> sides_;
};
