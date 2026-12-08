#include "Item.h"
#include <cmath>

void Item::Initialize(EngineCommon* engineCommon, Model* model) {
	GameObject::Initialize(engineCommon, model);

	collider_.radius = 0.5f;
	SetDrawOffsetScale({ 0.4f, 0.4f, 0.4f });
	lifeTimer_ = lifeTimerMax_;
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

	float ratio = lifeTimer_ / lifeTimerMax_;
	size_t partCount = model_ ? model_->GetPartCount() : 0;
	if (type_ == 1) {
		SetEffectColor({1.f,1.f,0.f,1.f},1.f);
	}

	for (size_t i = 0; i < partCount; ++i) {
		Vector4 color = GetColor(i);
		float alpha = 0.5f * ratio + 0.5f * std::sin(bobTimer_ * 2.0f + static_cast<float>(i));
		color.w = alpha;
		SetColor(i, color);
	}

	SetScale({ ratio + 0.1f ,ratio + 0.1f ,ratio + 0.1f });

	lifeTimer_ -= deltaTime;
	if (lifeTimer_ <= 0.0f) {
		Destroy();
	}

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

	model_->SetPSOType(PSOType::Toon3D);
	model_->DrawWithTransform(materialAddresses, wvpResource_->GetGPUVirtualAddress());

	if (drawCollider_) {
		ball_->SetPSOType(PSOType::Wireframe);
		ball_->Draw();
	}
}
