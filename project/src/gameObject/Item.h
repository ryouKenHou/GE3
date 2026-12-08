#pragma once

#include "GameObject.h"

// Pickup dropped by enemies on death; grants the player an orbiting spare bullet when collected.
class Item : public GameObject {
public:
	void Initialize(EngineCommon* engineCommon, Model* model) override;
	void Update(float deltaTime) override;
	void Draw() override;

private:
	float bobTimer_ = 0.0f;
	Vector3 basePosition_{ 0.0f, 0.0f, 0.0f };
	bool basePositionCaptured_ = false;
};
