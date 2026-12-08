#pragma once

#include "GameObject.h"

enum class EnemyType {
	Normal,
	Running,
	Shooting,
};

class Enemy : public GameObject {
public:
	void Initialize(EngineCommon* engineCommon, Model* model) override;
	void Update(float deltaTime) override;
	void Draw() override;

	void SetMoveSpeed(float speed) { moveSpeed_ = speed; }
	void SetTurnSpeed(float speed) { turnSpeed_ = speed; }
	void SetContactDamage(float damage) { contactDamage_ = damage; }
	void SetHealth(float health) { health_ = maxHealth_ = health; }
	void SetTargetScale(const Vector3& scale) { targetScale_ = scale; }

	// Determines move speed multiplier, tint color, and special behavior (e.g. shooting).
	void SetEnemyType(EnemyType type) { enemyType_ = type; }
	EnemyType GetEnemyType() const { return enemyType_; }

	// Model used for the item dropped on death (injected by EnemySpawner).
	void SetItemModel(Model* itemModel) { itemModel_ = itemModel; }
	void SetItemDropChance(float chance) { itemDropChance_ = chance; }

	// Model used for bullets fired by the Shooting enemy type (injected by EnemySpawner).
	void SetBulletModel(Model* bulletModel) { bulletModel_ = bulletModel; }

	void TakeDamage(float amount);
	float GetHealth() const { return health_; }
	bool IsDead() const { return health_ <= 0.0f; }

	bool IsSpawning() const { return spawnTimer_ < spawnDuration_; }
	bool IsDying() const { return isDying_; }

	void Push(GameObject* other) {
		Vector3 toOther = other->GetPosition() - GetPosition();
		Vector3 pushDir = toOther.Normalized();
		other->SetVelocity(other->GetVelocity() + pushDir * 1.0f);
	}

private:
	void StartDying();
	void HandleShooting(float deltaTime, const Vector3& playerPosition);

	EnemyType enemyType_ = EnemyType::Normal;

	float moveSpeed_ = 2.0f;
	float turnSpeed_ = 8.0f;
	float contactDamage_ = 1.0f;

	float health_ = 20.0f;
	float maxHealth_ = 20.0f;

	// --- Spawn animation ---
	float spawnTimer_ = 0.0f;
	float spawnDuration_ = 0.5f;
	Vector3 targetScale_{ 0.6f, 0.6f, 0.6f };

	// --- Death animation ---
	bool isDying_ = false;
	float deathTimer_ = 0.0f;
	float deathDuration_ = 0.5f;

	Model* itemModel_ = nullptr;
	float itemDropChance_ = 1.0f;

	// --- Shooting enemy type ---
	Model* bulletModel_ = nullptr;
	float shootTimer_ = 0.0f;
	float shootInterval_ = 3.0f;
	float bulletSpeed_ = 6.0f;
	float bulletDamage_ = 1.0f;
	static constexpr int kShotBulletCount = 3;
	static constexpr float kShotSpreadAngle = 0.35f; // radians between adjacent bullets

	bool outlineEnabled_ = true;
};

