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
	size_t partCount = model_ ? model_->GetPartCount() : 0;
	if (partCount == 0) {
		partCount = 1; // keep at least one slot for template/procedural models
	}

	materialInstances_.resize(partCount);
	for (size_t i = 0; i < materialInstances_.size(); ++i) {
		auto& instance = materialInstances_[i];
		instance.resource = CreateBufferResource(engineCommon_->GetDevice(), sizeof(Material));
		instance.resource->Map(0, nullptr, reinterpret_cast<void**>(&instance.data));

		Material baseMaterial = (model_ && i < model_->GetPartCount())
			? model_->GetPartDefaultMaterial(i)
			: Material{ {1.0f, 1.0f, 1.0f, 1.0f}, 1 };

		*instance.data = baseMaterial;
		instance.data->uvTransform = Matrix4x4::Identity();
	}

	ball_ = std::make_unique<Model>();
	ball_->Initialize(engineCommon_);
	ball_->UsingTemplateModel(1);
}

void GameObject::UpdateTransform(const Matrix4x4& viewProjectionMatrix) {
	if (!isTransformDirty_) {
		return;
	}

	Transform drawTransform = transform_;
	Matrix4x4 worldMatrix = Matrix4x4::MakeAffineMatrix(drawTransform.scale, drawTransform.rotation, drawTransform.translation);	
	Matrix4x4 effectOffsetMatrix = Matrix4x4::MakeAffineMatrix(effectOffset_.scale, effectOffset_.rotation, effectOffset_.translation);
	Matrix4x4 drawOffsetMatrix = Matrix4x4::MakeAffineMatrix(drawOffset_.scale, drawOffset_.rotation, drawOffset_.translation);
	Matrix4x4 wvpMatrix = drawOffsetMatrix* effectOffsetMatrix * worldMatrix * viewProjectionMatrix;
	*wvpData_ = { wvpMatrix, worldMatrix };

	isTransformDirty_ = false;

	Matrix4x4 worldMatrixBall = Matrix4x4::MakeAffineMatrix({collider_.radius, collider_.radius, collider_.radius}, { 0.f,0.f,0.f }, transform_.translation);
	Matrix4x4 wvpMatrixBall = worldMatrixBall * viewProjectionMatrix;
	*ball_->wvpData = { wvpMatrixBall, worldMatrixBall };
}

void GameObject::Draw() {
	if (!isActive_ || isDestroyed_ || model_ == nullptr) {
		return;
	}

	std::vector<D3D12_GPU_VIRTUAL_ADDRESS> materialAddresses;
	materialAddresses.reserve(materialInstances_.size());
	for (auto& instance : materialInstances_) {
		materialAddresses.push_back(instance.resource->GetGPUVirtualAddress());
	}

	model_->DrawWithTransform(materialAddresses, wvpResource_->GetGPUVirtualAddress());

	if (drawCollider_) {
		// Draw collider as a wireframe sphere (for debug purposes)
		// This assumes you have a method to draw a sphere given center and radius.
		ball_->SetPSOType(PSOType::Wireframe);
		ball_->Draw();
	}
}

void GameObject::UpdateHitFlash(float deltaTime) {
	if (flashTimer_ <= 0.0f) {
		return;
	}

	flashTimer_ = max(0.0f, flashTimer_ - deltaTime);

	// progress: 0 at the moment of the hit -> 1 once the flash has fully faded.
	float progress = flashDuration_ > 0.0f ? (1.0f - flashTimer_ / flashDuration_) : 1.0f;
	progress = std::clamp(progress, 0.0f, 1.0f);

	// Ease-IN quad on progress, then invert: holds near full intensity right
	// after the hit, then drops off faster toward the end.
	float intensity = 1.0f - (progress * progress);

	for (auto& instance : materialInstances_) {
		if (instance.data) {
			instance.data->effectColor = flashColor_;
			instance.data->effectColorIntensity = intensity;
		}
	}

	// --- Shake ---
	if (shakeMagnitude_ > 0.0f) {
		auto randomUnit = []() { return (static_cast<float>(std::rand()) / RAND_MAX) * 2.0f - 1.0f; }; // [-1, 1]

		float shakeAmount = shakeMagnitude_ * intensity; // fades out alongside the color flash
		effectOffset_.translation = {
			randomUnit() * shakeAmount,
			randomUnit() * shakeAmount,
			randomUnit() * shakeAmount
		};
		isTransformDirty_ = true;
	}

	if (flashTimer_ <= 0.0f) {
		// Flash fully ended: make sure we don't leave a stray offset/intensity applied.
		effectOffset_.translation = { 0.0f, 0.0f, 0.0f };
		isTransformDirty_ = true;

		for (auto& instance : materialInstances_) {
			if (instance.data) {
				instance.data->effectColorIntensity = 0.0f;
			}
		}
	}
}