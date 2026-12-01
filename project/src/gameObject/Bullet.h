#pragma once

#include "GameObject.h"
#include "ParticleTrailComponent.hpp"
class Bullet : public GameObject {
public:
	// direction must be a normalized world-space vector; rotationY is only used for visuals.
	void Setup(const Vector3& position, const Vector3& direction, float rotationY, float speed = 15.0f, float lifeTime = 4.0f);

	void Update(float deltaTime) override;
	void Draw() override;

private:
	Vector3 direction_{ 0.0f, 0.0f, 1.0f };
	float speed_ = 20.0f;
	float lifeTime_ = 3.0f;
	float aliveTime_ = 0.0f;

	bool outlineEnabled_ = true;

	ParticleTrailComponent trail_;
};