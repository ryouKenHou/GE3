#pragma once

#include "GameObject.h"
#include "ParticleTrailComponent.hpp"
#include <vector>
#include <algorithm>

class Bullet : public GameObject {
public:
	// direction must be a normalized world-space vector; rotationY is only used for visuals.
	void Setup(const Vector3& position, const Vector3& direction, float rotationY, float speed = 15.0f, float lifeTime = 4.0f);

	void Update(float deltaTime) override;
	void Draw() override;

	float GetDamage() const { return damage_; }
	void SetDamage(float damage) { damage_ = damage; }

	bool HasHit(int enemyID) const {
		return std::find(hitEnemyIDs_.begin(), hitEnemyIDs_.end(), enemyID) != hitEnemyIDs_.end();
	}
	void MarkHit(int enemyID) { hitEnemyIDs_.push_back(enemyID); }

	void SetType(int type) { type_ = type; }
	int GetType() const { return type_; }

private:
	Vector3 direction_{ 0.0f, 0.0f, 1.0f };
	float speed_ = 20.0f;
	float lifeTime_ = 3.0f;
	float aliveTime_ = 0.0f;
	float damage_ = 10.0f;

	bool outlineEnabled_ = true;
	int type_ = 0; // 0 = normal, 1 = special

	ParticleTrailComponent trail_;
	std::vector<int> hitEnemyIDs_;
};