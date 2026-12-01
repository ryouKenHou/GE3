#include "Player.h"
#include "InputSystem.h"
#include "GameObjectManager.h"
#include <cmath>

void Player::Update(float deltaTime) {
	HandleMove(deltaTime);
	HandleShoot(deltaTime);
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
	}
}