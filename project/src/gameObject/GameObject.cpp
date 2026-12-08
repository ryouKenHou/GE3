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

void GameObject::SetParent(GameObject* parent) {
    if (parent_ == parent) {
        return;
    }

    if (parent_) {
        auto& oldSiblings = parent_->children_;
        oldSiblings.erase(
            std::remove(oldSiblings.begin(), oldSiblings.end(), this),
            oldSiblings.end()
        );
    }

    parent_ = parent;

    if (parent_) {
        parent_->children_.push_back(this);

        const Transform& parentTransform = parent_->GetTransform();
        constexpr float kEpsilon = 1e-6f;

        Transform localTransform;
        localTransform.translation = transform_.translation - parentTransform.translation;
        localTransform.rotation = transform_.rotation - parentTransform.rotation;
        localTransform.scale = {
            std::abs(parentTransform.scale.x) > kEpsilon ? transform_.scale.x / parentTransform.scale.x : transform_.scale.x,
            std::abs(parentTransform.scale.y) > kEpsilon ? transform_.scale.y / parentTransform.scale.y : transform_.scale.y,
            std::abs(parentTransform.scale.z) > kEpsilon ? transform_.scale.z / parentTransform.scale.z : transform_.scale.z
        };

        transform_ = localTransform;
        isTransformDirty_ = true;
    }
}

void GameObject::MarkSubtreeTransformDirty() {
	isTransformDirty_ = true;
	for (auto* child : children_) {
		if (child) {
			child->MarkSubtreeTransformDirty();
		}
	}
}

void GameObject::Destroy() {
	if (isDestroyed_) {
		return;
	}
	isDestroyed_ = true;

	for (auto* child : children_) {
		if (!child) continue;

		if (parent_) {
			parent_->children_.push_back(child);
			child->parent_ = parent_;
		}
		else {
			child->parent_ = nullptr;
		}
	}
	children_.clear();

	if (parent_) {
		auto& siblings = parent_->children_;
		siblings.erase(
			std::remove(siblings.begin(), siblings.end(), this),
			siblings.end()
		);
		parent_ = nullptr;
	}
}

void GameObject::UpdateTransform(const Matrix4x4& viewProjectionMatrix) {

	if (!isTransformDirty_) {
		return;
	}

	Matrix4x4 localMatrix = Matrix4x4::MakeAffineMatrix(
		transform_.scale, transform_.rotation, transform_.translation);
	Matrix4x4 effectOffsetMatrix = Matrix4x4::MakeAffineMatrix(
		effectOffset_.scale, effectOffset_.rotation, effectOffset_.translation);
	Matrix4x4 drawOffsetMatrix = Matrix4x4::MakeAffineMatrix(
		drawOffset_.scale, drawOffset_.rotation, drawOffset_.translation);

	// 若有父節點，先套用父節點的世界矩陣
	Matrix4x4 combinedWorldMatrix = parent_
		? (parent_->GetWorldMatrix() * drawOffsetMatrix * effectOffsetMatrix * localMatrix)
		: (drawOffsetMatrix * effectOffsetMatrix * localMatrix);

	Matrix4x4 wvpMatrix = combinedWorldMatrix * viewProjectionMatrix;

	if (wvpData_) {
		*wvpData_ = { wvpMatrix, combinedWorldMatrix };
	}
	SetWorldMatrix(combinedWorldMatrix);
	isTransformDirty_ = false;

	// 通知子節點其父節點世界矩陣已更新
	for (auto* child : children_) {
		if (child) {
			child->MarkSubtreeTransformDirty();
		}
	}

	// Collider debug 球體（若 collider_ 有中心點偏移，可加上中心點）
	if (ball_ && ball_->wvpData) {
		Vector3 colliderCenter = combinedWorldMatrix.TransformPoint(combinedWorldMatrix, collider_.center); // 若無 TransformPoint 可先用 worldMatrixBall
		Matrix4x4 worldMatrixBall = Matrix4x4::MakeAffineMatrix(
			{ collider_.radius, collider_.radius, collider_.radius },
			{ 0.0f, 0.0f, 0.0f },
			colliderCenter
		);
		Matrix4x4 wvpMatrixBall = worldMatrixBall * viewProjectionMatrix;
		*ball_->wvpData = { wvpMatrixBall, worldMatrixBall };
	}
}

void GameObject::Draw() {
	if (!isActive_ || isDestroyed_ || !isVisible_ || model_ == nullptr) {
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
		effectOffset_.translation = effectOffset_.translation + Vector3{
			randomUnit() * shakeAmount,
			randomUnit() * shakeAmount,
			randomUnit() * shakeAmount
		};
		isTransformDirty_ = true;
	}

	if (flashTimer_ <= 0.0f) {
		// Flash fully ended: make sure we don't leave a stray offset/intensity applied.
		effectOffset_.translation = { 0.0f, 0.0f, 0.0f };
		shakeMagnitude_ = 0.0f;
		isTransformDirty_ = true;

		for (auto& instance : materialInstances_) {
			if (instance.data) {
				instance.data->effectColorIntensity = 0.0f;
			}
		}
	}
}