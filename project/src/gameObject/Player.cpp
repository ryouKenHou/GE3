#include "Player.h"
#include "InputSystem.h"
#include "GameObjectManager.h"
#include <cmath>

void Player::Initialize(EngineCommon* engineCommon, Model* model) {
	GameObject::Initialize(engineCommon, model);
	SetDrawOffsetScale({ 0.4f, 0.4f, 0.4f }); // scale down the player model
	SetDrawOffsetTranslation({ 0.0f, -0.9f, 0.0f }); // adjust the player's position to be on the ground

	collider_.radius = 0.5f;

	EmitterParams trailParams;
	trailParams.colorStart = { 0.4f, 0.8f, 1.0f, 1.0f }; // light blue
	trailParams.colorEnd = { 0.4f, 0.8f, 1.0f, 0.0f };
	trailParams.velocityMin = { -0.2f, 0.2f, -0.2f };
	trailParams.velocityMax = { 0.2f, 0.5f, 0.2f };
	trailParams.lifeTimeMin = 0.3f;
	trailParams.lifeTimeMax = 0.6f;
	trailParams.scaleStartMin = 0.08f;
	trailParams.scaleStartMax = 0.15f;
	trailParams.emitRate = 20.0f;

	trail_.Attach(engineCommon_, "player_trail", trailParams, 128);
}

void Player::Update(float deltaTime) {
	HandleMove(deltaTime);
	HandleShoot(deltaTime);
	trail_.SyncPosition(GetPosition());
}

void Player::TakeDamage(float amount) {
	if (IsDead()) {
		return;
	}

	health_ -= amount;
	Flash({ 1.0f, 0.1f, 0.1f, 1.0f }, 0.3f);

	if (health_ <= 0.0f) {
		health_ = 0.0f;
	}
}

void Player::HandleMove(float deltaTime) {
	InputSystem& input = GetEngineCommon()->GetInputSystem();

	Vector3 moveDir{ 0.0f, 0.0f, 0.0f };

	if (input.IsKeyHeld(DIK_W)) { moveDir.z += 1.0f; }
	if (input.IsKeyHeld(DIK_S)) { moveDir.z -= 1.0f; }
	if (input.IsKeyHeld(DIK_D)) { moveDir.x += 1.0f; }
	if (input.IsKeyHeld(DIK_A)) { moveDir.x -= 1.0f; }

	if (moveDir.Length() <= 0.0001f) {
		return; // no input: keep current position/facing
	}

	moveDir.Normalize();

	// Move
	SetPosition(GetPosition() + moveDir * (moveSpeed_ * deltaTime));

	// Turn to face the movement direction (smoothly rotate current facing toward moveDir).
	float targetYaw = std::atan2(moveDir.x, moveDir.z);
	float currentYaw = GetRotation().y;

	// Shortest-path angle difference, wrapped to [-pi, pi].
	float deltaYaw = targetYaw - currentYaw;
	constexpr float kPi = 3.14159265358979323846f;
	while (deltaYaw > kPi) deltaYaw -= 2.0f * kPi;
	while (deltaYaw < -kPi) deltaYaw += 2.0f * kPi;

	float maxStep = turnSpeed_ * deltaTime;
	float appliedYaw = (std::abs(deltaYaw) <= maxStep) ? targetYaw : currentYaw + (deltaYaw > 0.0f ? maxStep : -maxStep);

	SetRotation({ GetRotation().x, appliedYaw, GetRotation().z });
	facing_ = { std::sin(appliedYaw), 0.0f, std::cos(appliedYaw) };
}

void Player::HandleShoot(float deltaTime) {
	shootTimer_ -= deltaTime;

	InputSystem& input = GetEngineCommon()->GetInputSystem();
	if (shootTimer_ <= 0.0f && input.IsKeyHeld(DIK_SPACE) && bulletModel_ != nullptr) {
		shootTimer_ = shootCooldown_;

		constexpr float kSpawnOffset = 1.0f; // spawn slightly in front of the player
		Vector3 spawnPos = GetPosition() + facing_ * kSpawnOffset;
		float rotationY = std::atan2(facing_.x, facing_.z);

		Bullet* bullet = GameObjectManager::GetInstance().CreateGameObject<Bullet>("Bullet", bulletModel_);
		bullet->Setup(spawnPos, facing_, rotationY);
		bullet->setIsVisible(true);
		//bullet->SetShowCollider(true);
	}
}

void Player::Draw(){
	if (!isActive_ || isDestroyed_ || model_ == nullptr) {
		return;
	}

	std::vector<D3D12_GPU_VIRTUAL_ADDRESS> materialAddresses;
	materialAddresses.reserve(materialInstances_.size());
	for (auto& instance : materialInstances_) {
		materialAddresses.push_back(instance.resource->GetGPUVirtualAddress());
	}

	if (outlineEnabled_) {
		model_->SetPSOType(PSOType::Outline);
		model_->DrawWithTransform(materialAddresses, wvpResource_->GetGPUVirtualAddress());
		model_->SetPSOType(PSOType::Toon3D); // or Toon3D, restore normal pass
	}

	model_->DrawWithTransform(materialAddresses, wvpResource_->GetGPUVirtualAddress());

	if (drawCollider_) {
		// Draw collider as a wireframe sphere (for debug purposes)
		// This assumes you have a method to draw a sphere given center and radius.
		ball_->SetPSOType(PSOType::Wireframe);
		ball_->Draw();
	}
}