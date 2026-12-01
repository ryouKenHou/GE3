#pragma once

#include "GameObject.h"
#include "Bullet.h"
#include "ParticleTrailComponent.hpp"

class Player : public GameObject {
public:
	// bulletModel is the Model the spawned Bullets will render with.
	void SetBulletModel(Model* bulletModel) { bulletModel_ = bulletModel; }

	void SetMoveSpeed(float speed) { moveSpeed_ = speed; }
	void SetRotationSpeed(float speed) { turnSpeed_ = speed; }
	void SetShootCooldown(float seconds) { shootCooldown_ = seconds; }

	void TakeDamage(float amount);
	float GetHealth() const { return health_; }
	bool IsDead() const { return health_ <= 0.0f; }

	void Update(float deltaTime) override;
	void Initialize(EngineCommon* engineCommon, Model* model) override;
	void Draw() override;

private:
	void HandleMove(float deltaTime);
	void HandleShoot(float deltaTime);

	Model* bulletModel_ = nullptr;

	float moveSpeed_ = 5.0f;   // units/second
	float turnSpeed_ = 15.0f;  // radians/second (how fast the player rotates to face movement)
	float shootCooldown_ = 1.25f;
	float shootTimer_ = 0.0f;

	// Current facing direction in the XZ plane (used for both visual rotation and bullet direction).
	Vector3 facing_{ 0.0f, 0.0f, 1.0f };
	bool outlineEnabled_ = true;
	ParticleTrailComponent trail_;

	float health_ = 100.0f;
};