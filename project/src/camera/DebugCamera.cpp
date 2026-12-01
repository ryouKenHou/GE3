#include "DebugCamera.h"
#include <cstdlib>

//DebugCamera::DebugCamera() {
//	rotation_ = { 0, 0, 0 };
//	translation_ = { 0, 0, 0 };
//	viewMatrix_ = Matrix4x4::Identity();
//	projectionMatrix_ = Matrix4x4::Identity();
//}
//
//DebugCamera::~DebugCamera() {
//	// Destructor implementation (if needed)
//}

void DebugCamera::Initialize(int kClientWidth, int kClientHeight, Transform cameraTransform) {
	translation_ = cameraTransform.translation;

	Matrix4x4 rotationXMatrix = Matrix4x4::MakeRotationXMatrix(cameraTransform.rotation.x);
	Matrix4x4 rotationYMatrix = Matrix4x4::MakeRotationYMatrix(cameraTransform.rotation.y);
	Matrix4x4 rotationZMatrix = Matrix4x4::MakeRotationZMatrix(cameraTransform.rotation.z);

	matRot_ = rotationXMatrix * rotationYMatrix * rotationZMatrix;

	Matrix4x4 translateMatrix = Matrix4x4::MakeTranslateMatrix(translation_);
	Matrix4x4 scaleMatrix = Matrix4x4::MakeScaleMatrix({ 1.f,1.f,1.f });

	Matrix4x4 cameraMatrix = scaleMatrix * matRot_ * translateMatrix;
	viewMatrix_ = Matrix4x4::Inverse(cameraMatrix);
	projectionMatrix_ = Matrix4x4::MakePerspectiveFovMatrix(0.45f, static_cast<float>(kClientWidth) / static_cast<float>(kClientHeight), 0.1f, 100.0f);
}

void DebugCamera::Update(BYTE key[256]) {
	const float rotationSpeed = 0.02f;

	if (isControlRotationEnabled_) {
		Matrix4x4 matRotDelta = Matrix4x4::Identity();

		if (key[DIK_LEFT]) {
			matRotDelta = matRotDelta * Matrix4x4::MakeRotationYMatrix(-rotationSpeed);
		}
		if (key[DIK_RIGHT]) {
			matRotDelta = matRotDelta * Matrix4x4::MakeRotationYMatrix(rotationSpeed);
		}
		if (key[DIK_UP]) {
			matRotDelta = matRotDelta * Matrix4x4::MakeRotationXMatrix(-rotationSpeed);
		}
		if (key[DIK_DOWN]) {
			matRotDelta = matRotDelta * Matrix4x4::MakeRotationXMatrix(rotationSpeed);
		}

		matRot_ = matRotDelta * matRot_;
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
		Vector3 forward = lookAtTarget_ - translation_;
		if (forward.Length() > 0.0001f) {
			forward.Normalize();
			Vector3 worldUp{ 0.0f, 1.0f, 0.0f };
			if (std::abs(forward.Dot(worldUp)) > 0.999f) {
				worldUp = { 0.0f, 0.0f, 1.0f }; // avoid degenerate cross product when looking straight up/down
			}
			Vector3 right{
				worldUp.y * forward.z - worldUp.z * forward.y,
				worldUp.z * forward.x - worldUp.x * forward.z,
				worldUp.x * forward.y - worldUp.y * forward.x
			};
			right.Normalize();
			Vector3 up{
				forward.y * right.z - forward.z * right.y,
				forward.z * right.x - forward.x * right.z,
				forward.x * right.y - forward.y * right.x
			};

			// Row convention matches existing code: row0=right, row1=up, row2=-forward
			matRot_ = Matrix4x4(
				right.x, right.y, right.z, 0.0f,
				up.x, up.y, up.z, 0.0f,
				-forward.x, -forward.y, -forward.z, 0.0f,
				0.0f, 0.0f, 0.0f, 1.0f
			);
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
	} else {
		shakeOffset_ = { 0.0f, 0.0f, 0.0f };
	}
}