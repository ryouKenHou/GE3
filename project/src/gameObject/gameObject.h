#pragma once

#include "EngineCommon.h"
#include "Model.h"

class GameObject {
public:
	virtual ~GameObject() = default;

	void Initialize(EngineCommon* engineCommon, Model* model);

	// Behavior hook: override in derived classes (Player, Bullet, ...) for per-frame logic.
	virtual void Update(float deltaTime) {}

	// Recomputes the WVP constant buffer only if the transform changed. Called by GameObjectManager
	// after Update(), once the camera's view-projection matrix for this frame is known.
	void UpdateTransform(const Matrix4x4& viewProjectionMatrix);

	virtual void Draw();

	// --- Lifecycle ---
	bool IsDestroyed() const { return isDestroyed_; }
	void Destroy() { isDestroyed_ = true; }

	bool IsActive() const { return isActive_; }
	void SetActive(bool active) { isActive_ = active; }

	// --- Identification ---
	const std::string& GetName() const { return name_; }
	void SetName(const std::string& name) { name_ = name; }

	// --- Model ---
	Model* GetModel() const { return model_; }
	void SetModel(Model* model) { model_ = model; }

	// --- Transform ---
	const Transform& GetTransform() const { return transform_; }
	void SetTransform(const Transform& transform) {
		transform_ = transform;
		isTransformDirty_ = true;
	}


	const Vector3& GetPosition() const { return transform_.translation; }
	void SetPosition(const Vector3& pos) {
		transform_.translation = pos;
		isTransformDirty_ = true;
	}

	const Vector3& GetRotation() const { return transform_.rotation; }
	void SetRotation(const Vector3& rot) {
		transform_.rotation = rot;
		isTransformDirty_ = true;
	}

	const Vector3& GetScale() const { return transform_.scale; }
	void SetScale(const Vector3& scale) {
		transform_.scale = scale;
		isTransformDirty_ = true;
	}

	// Forces the WVP to be recomputed next UpdateTransform() call even if the transform
	// itself didn't change (useful when only the camera moved).
	void MarkTransformDirty() { isTransformDirty_ = true; }

	// --- Material (per-instance) ---
	void SetColor(const Vector4& color) {
		if (materialData_) {
			materialData_->color = color;
		}
	}

	void SetEnableLighting(bool enable) {
		if (materialData_) {
			materialData_->enableLighting = enable ? 1 : 0;
		}
	}

	void setIsVisible(bool isVisible) {
		isVisible_ = isVisible;
	}

	bool IsVisible() const { return isVisible_; }

protected:
	EngineCommon* GetEngineCommon() const { return engineCommon_; }

	EngineCommon* engineCommon_ = nullptr;
	Model* model_ = nullptr; // non-owning: mesh/texture can be shared across instances

	std::string name_;
	bool isActive_ = true;
	bool isDestroyed_ = false;
	bool isVisible_ = false;

	Transform transform_{ { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
	bool isTransformDirty_ = true;

	// Per-instance constant buffers so multiple GameObjects can share one Model
	// while keeping independent transforms/materials.
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	TransformationMatrix* wvpData_ = nullptr;
	Material* materialData_ = nullptr;
};
