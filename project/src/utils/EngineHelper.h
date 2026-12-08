#pragma once
#include <vector>
#include <assert.h>
#include "Matrix4x4.hpp"
#include <d3d12.h>
#include <wrl.h>
#include <comdef.h>
#include <format>

struct Vector2 {
	float x, y;

	float Length() {
		return sqrt(x * x + y * y);
	}

	Vector2 Normalized() {
		float len = Length();
		if (len > 0.0f) {
			return { x / len, y / len };
		}
		return { 0.0f, 0.0f };
	}

	Vector2 operator+(const Vector2& other) const {
		return { x + other.x, y + other.y };
	}

	Vector2 operator*(float scalar) const {
		return { x * scalar, y * scalar };
	}
};

struct VertexData {
	Vector4 position;
	Vector2 texcoord;
	Vector3 normal;
};

struct Material {
	Vector4 color;
	int32_t enableLighting;
	float effectColorIntensity;
	float padding[2]; // Padding to make the size of Material a multiple of 16 bytes
	Vector4 effectColor;
	Matrix4x4 uvTransform;
};

struct TransformationMatrix {
	Matrix4x4 WVP;
	Matrix4x4 World;
};

struct DirectionalLight {
	Vector4 color;
	Vector3 direction;
	float intensity;
};

// loadobjfile related structs
struct MaterialData {
	std::string textureFilePath;
	Vector4 diffuseColor = { 1.0f, 1.0f, 1.0f, 1.0f };
};

struct MeshPart {
	std::vector<VertexData> vertices;
	MaterialData material;

};

struct ModelData {
	std::vector<MeshPart> parts;
};

struct CollidedInfo {
	int objectID = -1; // ID of the object this one collided with
	float collisionTime = 0.0f; // Time of collision in seconds
};

struct SphereCollider {
	Vector3 center;
	float radius;
	bool isCollidable = true;
	std::vector<CollidedInfo> collidingObjectInfos; // Information about GameObjects currently colliding with this sphere
};

inline Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(ID3D12Device* device, size_t sizeInBytes) {
	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	resourceDesc.Width = sizeInBytes;
	resourceDesc.Height = 1;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.MipLevels = 1;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	Microsoft::WRL::ComPtr<ID3D12Resource> resource = nullptr;
	HRESULT hr = device->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_GENERIC_READ,
		nullptr,
		IID_PPV_ARGS(&resource)
	);
	assert(SUCCEEDED(hr));
	return resource;
}


// Utility functions for the engine
#include <fstream>
#include <sstream>
#include <iomanip>

namespace StrHelper{
	inline std::string ToStr(const Vector3& v) {
		std::ostringstream oss;
		oss << v.x << "," << v.y << "," << v.z;
		return oss.str();
	}

	inline std::string ToStr(const Vector4& v) {
		std::ostringstream oss;
		oss << v.x << "," << v.y << "," << v.z << "," << v.w;
		return oss.str();
	}

	inline Vector3 ParseVector3(const std::string& s) {
		Vector3 v{};
		sscanf_s(s.c_str(), "%f,%f,%f", &v.x, &v.y, &v.z);
		return v;
	}

	inline Vector4 ParseVector4(const std::string& s) {
		Vector4 v{};
		sscanf_s(s.c_str(), "%f,%f,%f,%f", &v.x, &v.y, &v.z, &v.w);
		return v;
	}

	// Splits a "key=value" line. Returns false if the line isn't a valid pair.
	inline bool SplitKeyValue(const std::string& line, std::string& key, std::string& value) {
		size_t eq = line.find('=');
		if (eq == std::string::npos) {
			return false;
		}
		key = line.substr(0, eq);
		value = line.substr(eq + 1);
		return true;
	}
}