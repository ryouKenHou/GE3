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
	GameObject::Update(deltaTime);
	HandlePlayerModelAnimation(deltaTime);
	HandleMove(deltaTime);
	HandleShoot(deltaTime);
	trail_.SyncPosition(GetPosition());
	UpdateOrbitingBullets(deltaTime);
}

void Player::TakeDamage(float amount) {
	if (IsDead()) {
		return;
	}

	health_ -= amount;
	engineCommon_->PlayAudio("stun");

	Flash({ 1.0f, 0.1f, 0.1f, 1.0f }, 0.3f);

	if (health_ <= 0.0f) {
		health_ = 0.0f;
	}
}

void Player::HandlePlayerModelAnimation(float deltaTime) {
	animationTimer_ += deltaTime;
	effectOffset_.translation.x = 0;
	effectOffset_.translation.z = 0;
	effectOffset_.translation.y = 0.7f + 0.2f * std::sin(animationTimer_ * 3.0f);

	if (moveDir_.Length() > 0.0001f) {
		animationTargetRotationX_ = animationRotationMax_;
	}
	else {
		animationTargetRotationX_ = 0.0f;
	}

	// Smoothly interpolate the current rotation toward the target rotation.
	float rotationDiff = animationTargetRotationX_ - transform_.rotation.x;
	float maxStep = animationRotationSpeed_ * deltaTime;
	if (std::abs(rotationDiff) <= maxStep) {
		transform_.rotation.x = animationTargetRotationX_;
	}
	else {
		transform_.rotation.x += (rotationDiff > 0.0f ? maxStep : -maxStep);
	}

}

void Player::HandleMove(float deltaTime) {
	InputSystem& input = GetEngineCommon()->GetInputSystem();

	velocity_ = velocity_ * 0.6f;
	if (velocity_.Length() < 0.0001f) {
		velocity_ = { 0.0f, 0.0f, 0.0f };
	}

	Vector3 moveDir{ 0.0f, 0.0f, 0.0f };
	float x, y;
	if (input.GamePadConnected()) {
		input.GamePadLeftStick(x, y);
		moveDir.x = x;
		moveDir.z = y;
	}

	if (input.IsKeyHeld(DIK_W)) { moveDir.z += 1.0f; }
	if (input.IsKeyHeld(DIK_S)) { moveDir.z -= 1.0f; }
	if (input.IsKeyHeld(DIK_D)) { moveDir.x += 1.0f; }
	if (input.IsKeyHeld(DIK_A)) { moveDir.x -= 1.0f; }

	if (moveDir.Length() <= 0.0001f) {
		moveDir_ = moveDir;
		return; // no input: keep current position/facing
	}

	moveDir.Normalize();
	moveDir_ = moveDir;

	// Move
	velocity_ = moveDir * moveSpeed_;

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
	if (orbitVisuals_.size()<=3) {
		bool allready = true;
		for (auto& orbit : orbitVisuals_) {
			if (!orbit.readyToShoot) {
				allready = false;
				break;
			}
		}

		if (orbitVisuals_.size() < 3 && allready) {
			AddOrbitingBullet(0, false);
			regenTimer_ = regenCooldown_;
			if (orbitVisuals_.size() == 1) shootReady_ = false;
		}
		regenTimer_ -= deltaTime;
		
		for (auto& orbit : orbitVisuals_) {
			if (orbit.readyToShoot)continue;
			float ratio = std::clamp(1.0f - (regenTimer_ / regenCooldown_), 0.0f, 1.0f);
			orbit.object->SetScale({ 0.6f * ratio, 0.6f * ratio, 0.6f * ratio });
			if (regenTimer_ <= 0.f) {
				orbit.readyToShoot = true;
				regenTimer_ = regenCooldown_;
				shootReady_ = true;
			}
		}

		

		//constexpr float kSpawnOffset = 1.0f; // spawn slightly in front of the player
		//Vector3 spawnPos = GetPosition() + facing_ * kSpawnOffset;
		//float rotationY = std::atan2(facing_.x, facing_.z);

		//Bullet* bullet = GameObjectManager::GetInstance().CreateGameObject<Bullet>("Bullet", bulletModel_);
		//bullet->Setup(spawnPos, facing_, rotationY);
		//bullet->SetVisible(true);
		//bullet->SetShowCollider(true);
	}
	else {
		shootReady_ = true;
	}

	// Consume one orbiting spare bullet (if any) and fire an extra shot from its
	// current position, outward along the direction it was orbiting toward.
	if (shootTimer_ <= 0.f) {
		if (shootReady_ && (input.IsKeyHeld(DIK_SPACE) || input.IsGamePadButtonHeld(XINPUT_GAMEPAD_A)) && bulletModel_ != nullptr) {
			engineCommon_->PlayAudio("shoot");
			shootTimer_ = shootCooldown_;
			regenTimer_ = regenCooldown_;
			if(orbitVisuals_.size() <= 1)shootReady_ = false;
			OrbitVisual consumed = orbitVisuals_.back();
			orbitVisuals_.pop_back();

			Vector3 orbitPos = consumed.object->GetPosition();
			orbitPos.y = GetPosition().y; // keep the bullet on the same Y plane as the player
			Vector3 outwardDir = orbitPos - GetPosition();
			if (outwardDir.Length() > 0.0001f) {
				outwardDir = outwardDir.Normalized();
			}
			else {
				outwardDir = facing_;
			}
			float extraRotationY = std::atan2(outwardDir.x, outwardDir.z);

			Bullet* extraBullet = GameObjectManager::GetInstance().CreateGameObject<Bullet>("Bullet", bulletModel_);
			extraBullet->Setup(orbitPos, outwardDir, extraRotationY);
			extraBullet->SetType(consumed.type);
			extraBullet->SetVisible(true);

			consumed.object->Destroy();
			RespaceOrbitingBullets();
		}
	}

}

void Player::Draw() {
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

bool Player::AddOrbitingBullet(int type, bool ready) {
	if (static_cast<int>(orbitVisuals_.size()) >= kMaxOrbitingBullets || bulletModel_ == nullptr) {
		return false;
	}

	GameObject* visual = GameObjectManager::GetInstance().CreateGameObject<GameObject>("OrbitBullet", bulletModel_);
	visual->SetScale({ 0.4f, 0.4f, 0.4f });
	visual->SetVisible(true);

	size_t count = orbitVisuals_.size();
	float startAngle = orbitVisuals_.empty() ? 0.0f : orbitVisuals_.begin()->angleOffset;
	float targetAngleOffset = startAngle - 1.0f * 3.141592f;
	

	orbitVisuals_.insert(orbitVisuals_.begin(), { visual, type, 0.0f, ready ,targetAngleOffset });
	if (type == 1) {
		visual->SetEffectColor({ 1.0f, 0.95f, 0.1f, 1.0f }, 1.0f); // set effect color for special orbiting bullet
	}
	RespaceOrbitingBullets();
	return true;
}

void Player::RespaceOrbitingBullets() {
	constexpr float kPi = 3.14159265358979323846f;
	size_t count = orbitVisuals_.size();
	float startAngle = orbitVisuals_.back().angleOffset; // keep the last bullet's angle as the starting point
	for (size_t i = 0; i < count; i++) {
		orbitVisuals_[count-1-i].targetAngleOffset = startAngle + (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(count);
	}
}

void Player::UpdateOrbitingBullets(float deltaTime) {
	if (orbitVisuals_.empty()) {
		return;
	}

	orbitAngle_ -= orbitSpeed_ * deltaTime;

	Vector3 center = GetPosition();
	for (auto& orbit : orbitVisuals_) {
		float angleDiff = orbit.targetAngleOffset - orbit.angleOffset;
		orbit.angleOffset += angleDiff * std::clamp(deltaTime * 5.0f, 0.0f, 1.0f); // smooth interpolation
		float angle = (orbitAngle_ + orbit.angleOffset);
		Vector3 offset{ -std::sin(angle) * orbitRadius_, 0.5f, std::cos(angle) * orbitRadius_ };
		orbit.object->SetPosition(center + offset);
		orbit.object->SetRotation({ orbit.object->GetRotation().x, angle, orbit.object->GetRotation().z });
		if (orbit.readyToShoot) {
			orbit.object->SetScale({ 0.4f, 0.4f, 0.4f });
		}
	}
	if (orbitVisuals_.back().readyToShoot) {
		orbitVisuals_.back().object->SetScale({ 0.6f, 0.6f, 0.6f }); // last orbiting bullet is slightly larger
	}
}
