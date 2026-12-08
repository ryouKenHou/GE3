#include "Item.h"
#include <cmath>

void Item::Initialize(EngineCommon* engineCommon, Model* model) {
	GameObject::Initialize(engineCommon, model);

	collider_.radius = 0.5f;
	SetDrawOffsetScale({ 0.4f, 0.4f, 0.4f });
}

void Item::Update(float deltaTime) {
	if (!basePositionCaptured_) {
		basePosition_ = GetPosition();
		basePositionCaptured_ = true;
	}

	bobTimer_ += deltaTime;

	// Simple bob + spin so it reads as a pickup rather than static clutter.
	float bobOffset = std::sin(bobTimer_ * 2.0f) * 0.2f;
	Vector3 pos = basePosition_;
	pos.y += 0.5f + bobOffset;
	SetPosition(pos);

	SetRotation({ GetRotation().x, GetRotation().y + deltaTime * 2.0f, GetRotation().z });
}

void Item::Draw() {
	if (!isActive_ || isDestroyed_ || model_ == nullptr) {
		return;
	}

	std::vector<D3D12_GPU_VIRTUAL_ADDRESS> materialAddresses;
	materialAddresses.reserve(materialInstances_.size());
	for (auto& instance : materialInstances_) {
		materialAddresses.push_back(instance.resource->GetGPUVirtualAddress());
	}

	model_->SetPSOType(PSOType::Outline);
	model_->DrawWithTransform(materialAddresses, wvpResource_->GetGPUVirtualAddress());

	model_->SetPSOType(PSOType::Toon3D);
	model_->DrawWithTransform(materialAddresses, wvpResource_->GetGPUVirtualAddress());

	if (drawCollider_) {
		ball_->SetPSOType(PSOType::Wireframe);
		ball_->Draw();
	}
}
