#pragma once

#include "GameObject.h"

// Pickup dropped by enemies on death; grants the player an orbiting spare bullet when collected.
class Item : public GameObject {
public:
	void Initialize(EngineCommon* engineCommon, Model* model) override;
	void Update(float deltaTime) override;
	void Draw() override;

	void SetType(int type) { type_ = type; }
	int GetType() const { return type_; }

private:
	float bobTimer_ = 0.0f;
	float lifeTimer_ = 12.0f;
	float lifeTimerMax_ = 12.0f;
	Vector3 basePosition_{ 0.0f, 0.0f, 0.0f };
	bool basePositionCaptured_ = false;
	int type_ = 0;
};
