#pragma once

#include "GameObject.h"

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

	// Model used for the item dropped on death (injected by EnemySpawner).
	void SetItemModel(Model* itemModel) { itemModel_ = itemModel; }
	void SetItemDropChance(float chance) { itemDropChance_ = chance; }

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

	float moveSpeed_ = 2.0f;
	float turnSpeed_ = 8.0f;
	float contactDamage_ = 10.0f;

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
	float itemDropChance_ = 0.5f;

	bool outlineEnabled_ = true;
};

