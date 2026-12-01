#pragma once

#include "GameObject.h"

class Bullet : public GameObject {
public:
	// direction must be a normalized world-space vector; rotationY is only used for visuals.
	void Setup(const Vector3& position, const Vector3& direction, float rotationY, float speed = 20.0f, float lifeTime = 3.0f);

	void Update(float deltaTime) override;

private:
	Vector3 direction_{ 0.0f, 0.0f, 1.0f };
	float speed_ = 20.0f;
	float lifeTime_ = 3.0f;
	float aliveTime_ = 0.0f;
};