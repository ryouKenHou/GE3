#pragma once

#include "EngineCommon.h"
#include "Model.h"

class GameObject {
public:
	GameObject() = default;
	virtual ~GameObject() = default;
	GameObject(const GameObject&) = delete;
	GameObject& operator=(const GameObject&) = delete;

	void SetVisible(bool isVisible) { isVisible_ = isVisible; }

	virtual void Initialize(EngineCommon* engineCommon, Model* model);

	// Behavior hook: override in derived classes (Player, Bullet, ...) for per-frame logic.
	virtual void Update(float deltaTime) {
		HandleVelocity(deltaTime);
	}

	// Recomputes the WVP constant buffer only if the transform changed. Called by GameObjectManager
	// after Update(), once the camera's view-projection matrix for this frame is known.
	void UpdateTransform(const Matrix4x4& viewProjectionMatrix);

	virtual void Draw();

	// --- Lifecycle ---
	bool IsDestroyed() const { return isDestroyed_; }
	void Destroy();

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
		for (auto& instance : materialInstances_) {
			if (instance.data) {
				instance.data->color = color;
			}
		}
	}

	// Tints a single submesh (e.g. "body" vs "visor" on a character model).
	void SetColor(size_t partIndex, const Vector4& color) {
		if (partIndex < materialInstances_.size() && materialInstances_[partIndex].data) {
			materialInstances_[partIndex].data->color = color;
		}
	}
	Vector4 GetColor(size_t partIndex) const {
		if (partIndex < materialInstances_.size() && materialInstances_[partIndex].data) {
			return materialInstances_[partIndex].data->color;
		}
		return { 1.0f, 1.0f, 1.0f, 1.0f }; // default color if invalid index
	}

	const Vector4& GetEffectColor() const { return flashColor_; }
	void SetEffectColor(const Vector4& color, float intensity) {
		for (auto& instance : materialInstances_) {
			if (instance.data) {
				instance.data->effectColor = color;
				instance.data->effectColorIntensity = intensity;
			}
		}; 
	}
	void SetFlashColor(const Vector4& color) { flashColor_ = color; }
	

	size_t GetPartCount() const { return materialInstances_.size(); }

	void SetEnableLighting(bool enable) {
		for (auto& instance : materialInstances_) {
			if (instance.data) {
				instance.data->enableLighting = enable ? 1 : 0;
			}
		}
	}

	bool IsVisible() const { return isVisible_; }

	void  SetDrawOffset(const Transform& offset) {
		drawOffset_ = offset;
		isTransformDirty_ = true;
	}
	void  SetDrawOffsetTranslation(const Vector3& translation) {
		drawOffset_.translation = translation;
		isTransformDirty_ = true;
	}
	void SetDrawOffsetRotation(const Vector3& rotation) {
		drawOffset_.rotation = rotation;
		isTransformDirty_ = true;
	}
	void SetDrawOffsetScale(const Vector3& scale) {
		drawOffset_.scale = scale;
		isTransformDirty_ = true;
	}

	const Transform& GetDrawOffset() const { return drawOffset_; }

	void Flash(const Vector4& flashColor, float duration, float shakeMagnitude = 0.10f) {
		flashColor_ = flashColor;
		flashDuration_ = duration;
		flashTimer_ = duration;
		shakeMagnitude_ = shakeMagnitude;
	}

	// Must be called once per frame regardless of whether Update() is overridden
	// (see GameObjectManager::Update, which calls this unconditionally).
	void UpdateHitFlash(float deltaTime);

	void SetShowCollider(bool show) { drawCollider_ = show; }
	const bool GetShowCollider() const { return drawCollider_; }
	const SphereCollider& GetCollider() const { return collider_; }
	void SetCollider(const SphereCollider& collider) { collider_ = collider; }
	void SetColliderRadius(float radius) { collider_.radius = radius; }

	int GetID() const { return id_; }
	void  SetID(int id) { id_ = id; }

	Matrix4x4 GetWorldMatrix() const { return worldMatrix_; }
	void SetWorldMatrix(const Matrix4x4& matrix) { worldMatrix_ = matrix; }
	void SetParent(GameObject* parent);

	virtual void HandleVelocity(float deltaTime) {
		transform_.translation = transform_.translation + velocity_ * deltaTime;
		isTransformDirty_ = true;
	}
	Vector3 GetVelocity() const { return velocity_; }
	void SetVelocity(const Vector3& velocity) { velocity_ = velocity; }


protected:
	EngineCommon* GetEngineCommon() const { return engineCommon_; }
	void MarkSubtreeTransformDirty();

	EngineCommon* engineCommon_ = nullptr;
	Model* model_ = nullptr; // non-owning: mesh/texture can be shared across instances

	std::string name_;
	int id_ = -1; // unique ID assigned by GameObjectManager
	bool isActive_ = true;
	bool isDestroyed_ = false;
	bool isVisible_ = false;

	Transform transform_{ { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
	Transform drawOffset_{ { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
	Transform effectOffset_{ { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
	bool isTransformDirty_ = true;

	Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };

	// Per-instance constant buffers so multiple GameObjects can share one Model
	// while keeping independent transforms/materials.
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;
	TransformationMatrix* wvpData_ = nullptr;

	struct MaterialInstance {
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		Material* data = nullptr;
	};
	std::vector<MaterialInstance> materialInstances_;

	// --- Hit flash state ---
	Vector4 flashColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	float flashDuration_ = 0.0f;
	float flashTimer_ = 0.0f; // counts down from flashDuration_ to 0
	float shakeMagnitude_ = 0.0f; // max per-axis jitter offset, in world units

	SphereCollider collider_{ {0.0f, 0.0f, 0.0f}, 4.0f };
	std::unique_ptr<Model> ball_;
	bool drawCollider_ = false;

	GameObject* parent_ = nullptr;
	std::vector <GameObject*> children_;
	Matrix4x4 worldMatrix_ = Matrix4x4::Identity();

};
