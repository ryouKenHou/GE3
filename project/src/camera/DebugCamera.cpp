#include "DebugCamera.h"
#include <cstdlib>

void DebugCamera::UpdateRotationMatrix() {
	Matrix4x4 rotationXMatrix = Matrix4x4::MakeRotationXMatrix(rotation_.x);
	Matrix4x4 rotationYMatrix = Matrix4x4::MakeRotationYMatrix(rotation_.y);
	Matrix4x4 rotationZMatrix = Matrix4x4::MakeRotationZMatrix(rotation_.z);

	matRot_ = rotationXMatrix * rotationYMatrix * rotationZMatrix;
}

void DebugCamera::Initialize(int kClientWidth, int kClientHeight, Transform cameraTransform) {
	translation_ = cameraTransform.translation;
	rotation_ = cameraTransform.rotation;

	UpdateRotationMatrix();

	Matrix4x4 translateMatrix = Matrix4x4::MakeTranslateMatrix(translation_);
	Matrix4x4 scaleMatrix = Matrix4x4::MakeScaleMatrix({ 1.f,1.f,1.f });

	Matrix4x4 cameraMatrix = scaleMatrix * matRot_ * translateMatrix;
	viewMatrix_ = Matrix4x4::Inverse(cameraMatrix);
	projectionMatrix_ = Matrix4x4::MakePerspectiveFovMatrix(0.45f, static_cast<float>(kClientWidth) / static_cast<float>(kClientHeight), 0.1f, 100.0f);
}

void DebugCamera::Update(BYTE key[256]) {
	const float rotationSpeed = 0.02f;

	if (isControlRotationEnabled_) {
		Vector3 deltaRotation = { 0, 0, 0 };

		if (key[DIK_LEFT]) {
			deltaRotation.y -= rotationSpeed;
		}
		if (key[DIK_RIGHT]) {
			deltaRotation.y += rotationSpeed;
		}
		if (key[DIK_UP]) {
			deltaRotation.x -= rotationSpeed;
		}
		if (key[DIK_DOWN]) {
			deltaRotation.x += rotationSpeed;
		}

		if (deltaRotation.x != 0.0f || deltaRotation.y != 0.0f || deltaRotation.z != 0.0f) {
			AddRotation(deltaRotation);
		}
	}
	if (isControlEnabled_) {
		const float moveSpeed = 0.1f;

		// Calculate forward, right, and up vectors based on the current rotation matrix
		Vector3 right = { matRot_.m[0][0], matRot_.m[0][1], matRot_.m[0][2] };    // row 0
		Vector3 up = { matRot_.m[1][0], matRot_.m[1][1], matRot_.m[1][2] };       // row 1
		Vector3 forward = { -matRot_.m[2][0], -matRot_.m[2][1], -matRot_.m[2][2] }; // -row 2 (negate for DirectX -Z forward)

		if (key[DIK_W]) {
			translation_ = translation_ - forward * moveSpeed;
		}
		if (key[DIK_S]) {
			translation_ = translation_ + forward * moveSpeed;
		}
		if (key[DIK_A]) {
			translation_ = translation_ - right * moveSpeed;
		}
		if (key[DIK_D]) {
			translation_ = translation_ + right * moveSpeed;
		}
		if (key[DIK_SPACE]) {
			translation_ = translation_ + up * moveSpeed;
		}
		if (key[DIK_LSHIFT]) {
			translation_ = translation_ - up * moveSpeed;
		}
	}

	if (lookAtEnabled_) {
		Vector3 forward = translation_ - lookAtTarget_; // <-- swapped: camera FROM target, not TO target

		if (forward.Length() > 0.0001f) {
			forward.Normalize();

			float pitch = std::atan2(forward.y, std::sqrt(forward.x * forward.x + forward.z * forward.z));
			float yaw = std::atan2(-forward.x, -forward.z);

			SetRotation({ pitch, yaw, 0.0f });
		}
	}

	// Update the view matrix based on the new rotation and translation
	Matrix4x4 translateMatrix = Matrix4x4::MakeTranslateMatrix(translation_);
	Matrix4x4 scaleMatrix = Matrix4x4::MakeScaleMatrix({ 1.f, 1.f, 1.f });
	Matrix4x4 cameraMatrix = scaleMatrix * matRot_ * translateMatrix;
	viewMatrix_ = Matrix4x4::Inverse(cameraMatrix);

	// ---------------- Camera shake ----------------
	// Note: this uses a fixed per-call decrement rather than deltaTime because
	// Update(BYTE key[256]) doesn't currently receive deltaTime; callers invoke
	// this roughly once per frame.
	if (shakeTimer_ > 0.0f) {
		shakeTimer_ -= 1.0f / 60.0f;
		float t = shakeTimer_ > 0.0f ? (shakeTimer_ / shakeDuration_) : 0.0f;
		float magnitude = shakeMagnitude_ * t;
		shakeOffset_.x = ((std::rand() % 200) / 100.0f - 1.0f) * magnitude;
		shakeOffset_.y = ((std::rand() % 200) / 100.0f - 1.0f) * magnitude;
	}
	else {
		shakeOffset_ = { 0.0f, 0.0f, 0.0f };
	}
}