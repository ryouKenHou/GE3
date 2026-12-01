#include "GameObject.h"

void GameObject::Initialize(EngineCommon* engineCommon, Model* model) {
	assert(engineCommon != nullptr);
	engineCommon_ = engineCommon;
	model_ = model;

	// WVP resource (per-instance)
	wvpResource_ = CreateBufferResource(engineCommon_->GetDevice(), sizeof(TransformationMatrix));
	wvpResource_->Map(0, nullptr, reinterpret_cast<void**>(&wvpData_));
	*wvpData_ = { Matrix4x4::Identity(), Matrix4x4::Identity() };

	// Material resource (per-instance)
	materialResource_ = CreateBufferResource(engineCommon_->GetDevice(), sizeof(Material));
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
	*materialData_ = { {1.f,1.f,1.f,1.f},1 };//model_->GetMaterial();
	materialData_->uvTransform = Matrix4x4::Identity();
}

void GameObject::UpdateTransform(const Matrix4x4& viewProjectionMatrix) {
	if (!isTransformDirty_) {
		return;
	}

	Matrix4x4 worldMatrix = Matrix4x4::MakeAffineMatrix(transform_.scale, transform_.rotation, transform_.translation);
	Matrix4x4 wvpMatrix = worldMatrix * viewProjectionMatrix;
	*wvpData_ = { wvpMatrix, worldMatrix };

	isTransformDirty_ = false;
}

void GameObject::Draw() {
	if (!isActive_ || isDestroyed_ || model_ == nullptr) {
		return;
	}

	model_->DrawWithTransform(materialResource_->GetGPUVirtualAddress(), wvpResource_->GetGPUVirtualAddress());
}