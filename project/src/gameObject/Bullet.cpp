#include "Bullet.h"

void Bullet::Setup(const Vector3& position, const Vector3& direction, float rotationY, float speed, float lifeTime) {
	direction_ = direction.Normalized();
	speed_ = speed;
	lifeTime_ = lifeTime;
	aliveTime_ = 0.0f;
	collider_.radius = 0.4f;

	SetPosition(position);
	SetRotation({ 1.50f, rotationY, 0.0f });
	SetScale({ 0.4f, 0.4f, 0.4f });

	SetDrawOffsetTranslation({ 0.0f, -0.70f, 0.0f });

	EmitterParams trailParams;
	trailParams.spawnPositionJitter = { 0.15f, 0.15f, 0.15f };
	trailParams.colorStart = { 0.4f, 0.8f, 1.0f, 1.0f };
	trailParams.colorEnd = { 0.8f, 0.8f, 1.0f, 0.0f };
	trailParams.velocityMin = { -0.1f, 0.15f, -0.1f };
	trailParams.velocityMax = { 0.1f, 0.25f, 0.1f };
	trailParams.lifeTimeMin = 0.35f;
	trailParams.lifeTimeMax = 0.7f;
	trailParams.scaleStartMin = 0.05f;
	trailParams.scaleStartMax = 0.35f;
	trailParams.emitRate = 80.0f;
	trailParams.colorVariance = 0.3f;

	// Unique name per bullet instance -- use "this" pointer to avoid collisions.
	trail_.Attach(GetEngineCommon(), "bullet_trail_" + std::to_string(reinterpret_cast<uintptr_t>(this)), trailParams, 128);
}

void Bullet::Update(float deltaTime) {
	SetPosition(GetPosition() + direction_ * (speed_ * deltaTime));

	trail_.SyncPosition(GetPosition());

	if (type_ == 1) {
		SetEffectColor({ 1.0f, 0.95f, 0.1f, 1.0f }, 1.0f); 
	}

	aliveTime_ += deltaTime;
	if (aliveTime_ >= lifeTime_) {
		Destroy();
	}
}

void Bullet::Draw() {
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