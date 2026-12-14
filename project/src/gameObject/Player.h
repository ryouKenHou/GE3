#pragma once

#include "GameObject.h"
#include "Bullet.h"
#include "ParticleTrailComponent.hpp"
#include <vector>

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

	// --- Orbiting spare bullets (collected from Items) ---
	bool AddOrbitingBullet(int type = 0, bool ready = true);
	int GetOrbitingBulletCount() const { return static_cast<int>(orbitVisuals_.size()); }
	static constexpr int kMaxOrbitingBullets = 5;

	void Update(float deltaTime) override;
	void Initialize(EngineCommon* engineCommon, Model* model) override;
	void Draw() override;

	 void HandleVelocity(float deltaTime) override {
		Vector3 newPosition = transform_.translation + velocity_ * deltaTime;
		if (Vector2(newPosition.x, newPosition.z).Length() <= 40.0f) {
			transform_.translation = newPosition;
	 }
		isTransformDirty_ = true;
	}

private:
	void HandleMove(float deltaTime);
	void HandleShoot(float deltaTime);
	void UpdateOrbitingBullets(float deltaTime);
	void RespaceOrbitingBullets();
	void HandlePlayerModelAnimation(float deltaTime);

	Model* bulletModel_ = nullptr;

	float moveSpeed_ = 5.0f;   // units/second
	float turnSpeed_ = 15.0f;  // radians/second (how fast the player rotates to face movement)
	float shootCooldown_ = 0.15f;
	float shootTimer_ = 0.0f;
	float regenTimer_ = 0.0f;
	float regenCooldown_ = 1.2f; // seconds between health regeneration ticks

	// Current facing direction in the XZ plane (used for both visual rotation and bullet direction).
	Vector3 facing_{ 0.0f, 0.0f, 1.0f };
	bool outlineEnabled_ = true;
	ParticleTrailComponent trail_;

	float health_ = 5.0f;

	// --- Orbiting spare bullets ---
	struct OrbitVisual {
		GameObject* object = nullptr;
		int type = 0; // 0 = normal, 1 = special
		float angleOffset = 0.0f; // radians, relative to orbitAngle_
		bool readyToShoot = true; // whether this orbiting bullet can be consumed to shoot
		float targetAngleOffset = 0.0f; // for smooth interpolation of angleOffset
	};
	std::vector<OrbitVisual> orbitVisuals_;
	float orbitAngle_ = 0.0f;      // current base rotation angle, radians
	float orbitSpeed_ = 2.5f;      // radians/second
	float orbitRadius_ = 0.8f;

	// --- Player model animation ---
	float animationTimer_ = 0.0f;
	float animationTargetRotationX_ = 0.0f; // target rotation angle for the player model, radians
	float animationRotationMax_ = 0.2f;
	float animationRotationSpeed_ = 1.0f; // radians/second
	Vector3 moveDir_{ 0.0f, 0.0f, 0.0f };
	bool shootReady_ = false;
};