#pragma once

#include "GameObject.h"
#include "ParticleTrailComponent.hpp"
// Simple projectile fired by shooting-type Enemies. Travels in a straight line
// toward the direction it was set up with, deals damage to the Player on contact.
class EnemyBullet : public GameObject {
public:
	void Setup(const Vector3& position, const Vector3& direction, float speed = 6.0f, float lifeTime = 4.0f, float damage = 1.0f);

	void Update(float deltaTime) override;

	float GetDamage() const { return damage_; }

private:
	Vector3 direction_{ 0.0f, 0.0f, 1.0f };
	float speed_ = 6.0f;
	float lifeTime_ = 4.0f;
	float aliveTime_ = 0.0f;
	float damage_ = 1.0f;

	ParticleTrailComponent trail_;
};
