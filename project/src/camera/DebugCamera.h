#pragma once

#include "Matrix4x4.hpp"

// ================= temp include =========================
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

// ========================================================


class DebugCamera {
private:
	// Euler angles (radians), in X, Y, Z order. This is the single source of
	// truth for manual rotation; matRot_ is rebuilt from it each time it changes.
	Vector3 rotation_ = { 0, 0, 0 };
	Matrix4x4 matRot_ = Matrix4x4::Identity();
	Vector3 translation_ = { 0,0,0 };
	Matrix4x4 viewMatrix_ = Matrix4x4::Identity();
	Matrix4x4 projectionMatrix_ = Matrix4x4::Identity();

	bool isControlEnabled_ = false;
	bool isControlRotationEnabled_ = true;

	// ---------------- Look-at target ----------------
	// When enabled, the camera's rotation is driven every Update() call to face
	// lookAtTarget_ (e.g. the player), overriding any manual rotation input.
	Vector3 lookAtTarget_ = { 0, 0, 0 };
	bool lookAtEnabled_ = false;

	// ---------------- Camera shake ----------------
	float shakeTimer_ = 0.0f;
	float shakeDuration_ = 0.0f;
	float shakeMagnitude_ = 0.0f;
	Vector3 shakeOffset_ = { 0,0,0 };

	// Rebuilds matRot_ from rotation_ (X * Y * Z order, matching Initialize()).
	void UpdateRotationMatrix();

public:

	void SetIsControlEnable(bool flag) { isControlEnabled_ = flag; };

	void SetIsControlRotationEnabled(bool flag) { isControlRotationEnabled_ = flag; }
	bool IsControlRotationEnabled() const { return isControlRotationEnabled_; }

	// Point of interest the camera should always face while look-at mode is enabled.
	void SetLookAtTarget(const Vector3& target) { lookAtTarget_ = target; }

	void SetLookAtEnabled(bool enabled) { lookAtEnabled_ = enabled; }
	bool IsLookAtEnabled() const { return lookAtEnabled_; }

	void Initialize(int kClientWidth, int kClientHeight, Transform transform);

	void Update(BYTE key[256]);

	// ---------------- Rotation control ----------------
	// Directly sets the camera's Euler rotation (radians) and rebuilds matRot_.
	void SetRotation(const Vector3& rotation) {
		rotation_ = rotation;
		UpdateRotationMatrix();
	}

	// Adds a delta rotation (radians) to the current rotation.
	void AddRotation(const Vector3& deltaRotation) {
		rotation_ = rotation_ + deltaRotation;
		UpdateRotationMatrix();
	}

	const Vector3& GetRotation() const { return rotation_; }

	// Starts a short camera shake (e.g. when the player shoots). Safe to call
	// repeatedly; restarts the shake with the given parameters.
	void Shake(float duration, float magnitude) {
		shakeTimer_ = duration;
		shakeDuration_ = duration;
		shakeMagnitude_ = magnitude;
	}

	Matrix4x4 getViewProjectionMatrix() const {
		Matrix4x4 shakeTranslate = Matrix4x4::MakeTranslateMatrix(shakeOffset_);
		return shakeTranslate * viewMatrix_ * projectionMatrix_;
	}


	Matrix4x4 GetBillboardMatrix() const {
		return matRot_;
	}

	void SetTranslation(const Vector3& translation) {
		translation_ = translation;
	}

	Vector3* GetTranslation() {
		return &translation_;
	}

	bool IsControlEnabled() const {
		return isControlEnabled_;
	}

	Vector3 GetShakeOffset() const {
		return shakeOffset_;
	}

	Vector3 GetTranslation() const {
		return translation_;
	}
};