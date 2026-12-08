#pragma once

#include "GameObjectManager.h"
#include "Enemy.h"
#include <cstdlib>
#include <cmath>

// Spawns Enemy instances over time in a ring around the player (minDistance..maxDistance).
class EnemySpawner {
public:
	void Initialize(Model* enemyModel) { enemyModel_ = enemyModel; }
	void SetItemModel(Model* itemModel) { itemModel_ = itemModel; }
	void SetBulletModel(Model* bulletModel) { bulletModel_ = bulletModel; }

	void SetSpawnInterval(float seconds) { spawnInterval_ = seconds; baseSpawnInterval_ = seconds; }
	void SetSpawnRange(float minDistance, float maxDistance) {
		minDistance_ = minDistance;
		maxDistance_ = maxDistance;
	}

	void Update(float deltaTime, const Vector3& playerPosition) {
		if (enemyModel_ == nullptr) {
			return;
		}

		elapsedTime_ += deltaTime;

		// Spawn rate increases over time: interval shrinks toward a floor.
		spawnInterval_ = max(kMinSpawnInterval, baseSpawnInterval_ - elapsedTime_ * kSpawnIntervalDecayPerSecond);

		spawnTimer_ += deltaTime;
		if (spawnTimer_ < spawnInterval_) {
			return;
		}
		spawnTimer_ = 0.0f;

		SpawnEnemy(playerPosition);
	}

private:
	void SpawnEnemy(const Vector3& playerPosition) {
		constexpr float kPi = 3.14159265358979323846f;

		float angle = (static_cast<float>(std::rand()) / RAND_MAX) * 2.0f * kPi;
		float t = static_cast<float>(std::rand()) / RAND_MAX;
		float distance = minDistance_ + t * (maxDistance_ - minDistance_);

		Vector3 offset{ std::sin(angle) * distance, 0.0f, std::cos(angle) * distance };
		Vector3 spawnPos = playerPosition + offset;

		// 60% normal, 20% shooting, 20% running.
		float roll = static_cast<float>(std::rand()) / RAND_MAX;
		EnemyType type = EnemyType::Normal;
		if (roll < 0.6f) {
			type = EnemyType::Normal;
		} else if (roll < 0.8f) {
			type = EnemyType::Shooting;
		} else {
			type = EnemyType::Running;
		}

		// Shooting/Running enemies get tougher as time goes on.
		float bonusHealth = elapsedTime_ * kHealthGrowthPerSecond;

		Enemy* enemy = GameObjectManager::GetInstance().CreateGameObject<Enemy>("Enemy", enemyModel_);
		enemy->SetEnemyType(type);
		enemy->SetTargetScale({ 0.6f, 0.6f , 0.6f  });
		enemy->SetPosition(spawnPos);
		enemy->SetItemModel(itemModel_);
		enemy->SetVisible(true);

		switch (type) {
		case EnemyType::Running:
			enemy->SetMoveSpeed(kBaseMoveSpeed * 1.5f);
			enemy->SetHealth(kBaseHealth + bonusHealth);
			enemy->SetTargetScale({ 0.6f + bonusHealth / 80.0f, 0.6f + bonusHealth / 80.0f, 0.6f + bonusHealth / 80.0f });
			enemy->SetColliderRadius(0.6f + bonusHealth / 80.0f);
			break;
		case EnemyType::Shooting:
			enemy->SetMoveSpeed(kBaseMoveSpeed * 0.2f);
			enemy->SetHealth(kBaseHealth + bonusHealth);
			enemy->SetBulletModel(bulletModel_);
			enemy->SetTargetScale({ 0.6f + bonusHealth / 80.0f, 0.6f + bonusHealth / 80.0f, 0.6f + bonusHealth / 80.0f });
			enemy->SetColliderRadius(0.6f + bonusHealth / 80.0f);
			break;
		default:
			enemy->SetMoveSpeed(kBaseMoveSpeed);
			break;
		}
	}

	Model* enemyModel_ = nullptr;
	Model* itemModel_ = nullptr;
	Model* bulletModel_ = nullptr;

	float spawnInterval_ = 5.0f;
	float baseSpawnInterval_ = 5.0f;
	float spawnTimer_ = 0.0f;
	float minDistance_ = 8.0f;
	float maxDistance_ = 15.0f;
	float elapsedTime_ = 0.0f;

	static constexpr float kBaseMoveSpeed = 2.0f;
	static constexpr float kBaseHealth = 20.0f;
	static constexpr float kHealthGrowthPerSecond = 0.5f;
	static constexpr float kSpawnIntervalDecayPerSecond = 0.002f;
	static constexpr float kMinSpawnInterval = 0.4f;
};
