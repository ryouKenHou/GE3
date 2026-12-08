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

	void SetSpawnInterval(float seconds) { spawnInterval_ = seconds; }
	void SetSpawnRange(float minDistance, float maxDistance) {
		minDistance_ = minDistance;
		maxDistance_ = maxDistance;
	}

	void Update(float deltaTime, const Vector3& playerPosition) {
		if (enemyModel_ == nullptr) {
			return;
		}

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

		Enemy* enemy = GameObjectManager::GetInstance().CreateGameObject<Enemy>("Enemy", enemyModel_);
		enemy->SetTargetScale({ 0.6f, 0.6f, 0.6f });
		enemy->SetPosition(spawnPos);
		enemy->SetItemModel(itemModel_);
		enemy->SetVisible(true);
	}

	Model* enemyModel_ = nullptr;
	Model* itemModel_ = nullptr;
	float spawnInterval_ = 2.0f;
	float spawnTimer_ = 0.0f;
	float minDistance_ = 8.0f;
	float maxDistance_ = 15.0f;
};
