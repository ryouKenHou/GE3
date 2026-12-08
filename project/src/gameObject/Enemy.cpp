#include "Enemy.h"
#include "GameObjectManager.h"
#include "Player.h"
#include "Item.h"
#include "EnemyBullet.h"
#include <cmath>
#include <algorithm>
#include <cstdlib>

void Enemy::Initialize(EngineCommon* engineCommon, Model* model) {
	GameObject::Initialize(engineCommon, model);

	collider_.radius = 0.6f;

	spawnTimer_ = 0.0f;
	// Start tiny and grow into targetScale_ over spawnDuration_ seconds.
	SetScale({ 0.01f, 0.01f, 0.01f });

	// Permanent tint applied via the hit-flash "effect color" channel, matching
	// how the model's effect color is already used for the on-hit flash.
	switch (enemyType_) {
	case EnemyType::Running:
		SetEffectColor({ 1.0f, 0.95f, 0.1f, 1.0f }, 1.0f); // yellow
		break;
	case EnemyType::Shooting:
		SetEffectColor({ 1.0f, 0.1f, 0.1f, 1.0f }, 1.0f); // red
		break;
	default:
		break;
	}
}

void Enemy::Update(float deltaTime) {
	GameObject::Update(deltaTime);

	velocity_ = velocity_ * 0.9f; // damping

	switch (enemyType_) {
	case EnemyType::Running:
		SetEffectColor({ 1.0f, 0.95f, 0.1f, 1.0f }, 1.0f); // yellow
		break;
	case EnemyType::Shooting:
		SetEffectColor({ 1.0f, 0.1f, 0.1f, 1.0f }, 1.0f); // red
		break;
	default:
		break;
	}

	if (isDying_) {
		deathTimer_ += deltaTime;
		float t = std::clamp(deathTimer_ / deathDuration_, 0.0f, 1.0f);
		Vector3 scale = targetScale_ * (1.0f - t);
		SetScale(scale);

		if (deathTimer_ >= deathDuration_) {
			Destroy();
		}
		return;
	}

	if (IsSpawning()) {
		spawnTimer_ += deltaTime;
		float t = std::clamp(spawnTimer_ / spawnDuration_, 0.0f, 1.0f);
		Vector3 scale = targetScale_ * t;
		SetScale(scale);
		return; // don't move/attack while playing the spawn animation
	}

	GameObject* playerObject = GameObjectManager::GetInstance().Find("Player");
	if (playerObject == nullptr) {
		return;
	}

	if (enemyType_ == EnemyType::Shooting) {
		HandleShooting(deltaTime, playerObject->GetPosition());
	}

	Vector3 toPlayer = playerObject->GetPosition() - GetPosition();
	float distance = toPlayer.Length();

	if (distance > 0.0001f) {
		Vector3 moveDir = toPlayer.Normalized();

		// Face the player.
		float targetYaw = std::atan2(moveDir.x, moveDir.z);
		float currentYaw = GetRotation().y;

		float deltaYaw = targetYaw - currentYaw;
		constexpr float kPi = 3.14159265358979323846f;
		while (deltaYaw > kPi) deltaYaw -= 2.0f * kPi;
		while (deltaYaw < -kPi) deltaYaw += 2.0f * kPi;

		float maxStep = turnSpeed_ * deltaTime;
		float appliedYaw = (std::abs(deltaYaw) <= maxStep) ? targetYaw : currentYaw + (deltaYaw > 0.0f ? maxStep : -maxStep);
		SetRotation({ GetRotation().x, appliedYaw, GetRotation().z });

		// Move toward the player.
		SetPosition(GetPosition() + moveDir * (moveSpeed_ * deltaTime));
	}

	// Contact damage: if close enough to the player, deal damage and destroy self.
	float contactDistance = collider_.radius + playerObject->GetCollider().radius;
	if (distance <= contactDistance) {
		Player* player = static_cast<Player*>(playerObject);
		player->TakeDamage(contactDamage_);
		Destroy();
	}
}

void Enemy::TakeDamage(float amount) {
	if (IsDead() || isDying_) {
		return;
	}

	health_ -= amount;
	Flash({ 1.0f, 0.1f, 0.1f, 1.0f }, 0.25f);

	if (health_ <= 0.0f) {
		health_ = 0.0f;
		StartDying();
		engineCommon_->PlayAudio("dead");
	}
}

void Enemy::HandleShooting(float deltaTime, const Vector3& playerPosition) {
	if (bulletModel_ == nullptr) {
		return;
	}

	shootTimer_ += deltaTime;
	if (shootTimer_ < shootInterval_) {
		return;
	}
	shootTimer_ = 0.0f;

	Vector3 toPlayer = playerPosition - GetPosition();
	if (toPlayer.Length() <= 0.0001f) {
		return;
	}
	Vector3 baseDir = toPlayer.Normalized();
	float baseAngle = std::atan2(baseDir.x, baseDir.z);

	// Fire kShotBulletCount bullets in a spread/fan pattern centered on the player.
	float startAngle = baseAngle - kShotSpreadAngle * (static_cast<float>(kShotBulletCount - 1) * 0.5f);
	for (int i = 0; i < kShotBulletCount; ++i) {
		float angle = startAngle + kShotSpreadAngle * static_cast<float>(i);
		Vector3 dir{ std::sin(angle), 0.0f, std::cos(angle) };

		EnemyBullet* bullet = GameObjectManager::GetInstance().CreateGameObject<EnemyBullet>("EnemyBullet", bulletModel_);
		bullet->Setup(GetPosition(), dir, bulletSpeed_, 4.0f, bulletDamage_);
		bullet->SetVisible(true);
	}
}

void Enemy::StartDying() {
	isDying_ = true;
	deathTimer_ = 0.0f;

	if (ParticleEmitter* burst = GetEngineCommon()->GetParticleManager().GetEmitter("enemy_death_burst")) {
		burst->Emit(GetPosition(), 40);
	}

	float roll = static_cast<float>(std::rand()) / RAND_MAX;
	if (roll < itemDropChance_ && itemModel_ != nullptr) {
		Item* item = GameObjectManager::GetInstance().CreateGameObject<Item>("Item", itemModel_);
		item->SetPosition(GetPosition());
		item->SetVisible(true);
		if (roll < itemDropChance_ * 0.5f){
			item->SetType(1);		
		}
	}
}

void Enemy::Draw() {
	if (!isActive_ || isDestroyed_ || model_ == nullptr) {
		return;
	}

	std::vector<D3D12_GPU_VIRTUAL_ADDRESS> materialAddresses;
	materialAddresses.reserve(materialInstances_.size());
	for (auto& instance : materialInstances_) {
		materialAddresses.push_back(instance.resource->GetGPUVirtualAddress());
	}

	if (outlineEnabled_) {
		//model_->SetPSOType(PSOType::Outline);
		//model_->DrawWithTransform(materialAddresses, wvpResource_->GetGPUVirtualAddress());

		model_->SetPSOType(PSOType::Toon3D);
	}

	model_->DrawWithTransform(materialAddresses, wvpResource_->GetGPUVirtualAddress());

	if (drawCollider_) {
		ball_->SetPSOType(PSOType::Wireframe);
		ball_->Draw();
	}
}
