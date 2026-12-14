#pragma once
#include <vector>
#include <unordered_map>
#include <random>
#include <string>
#include "EngineHelper.h"

class EngineCommon;

// ---------- Field system (applies to every emitter) ----------
struct AABB {
	Vector3 min{ -1.0f, -1.0f, -1.0f };
	Vector3 max{ 1.0f, 1.0f, 1.0f };

	bool Contains(const Vector3& p) const {
		return (p.x >= min.x && p.x <= max.x) &&
			(p.y >= min.y && p.y <= max.y) &&
			(p.z >= min.z && p.z <= max.z);
	}
};

enum class FieldType {
	Gravity,
	Acceleration,
};

struct ParticleField {
	FieldType type = FieldType::Gravity;
	AABB area{};
	Vector3 direction{ 0.0f, -1.0f, 0.0f };
	float strength = 9.8f;
	bool enabled = true;
};

// ---------- Particle type ----------
enum class ParticleType {
	Normal,   // big, slow-rising, soft fade
	Turbulence,  // small, fast, erratic, gravity-affected
};

struct ParticleData {
	Vector3 position;
	Vector3 velocity;

	float scaleStart = 0.3f;
	float scaleEnd = 0.0f;

	Vector4 colorStart{ 1.0f, 1.0f, 1.0f, 1.0f };
	Vector4 colorEnd{ 1.0f, 1.0f, 1.0f, 0.0f };

	float lifeTime = 1.0f;
	float currentTime = 0.0f;

	// Per-particle random seed used for spark turbulence so each spark wiggles differently.
	float turbulencePhase = 0.0f;
};

// All the tunable knobs for one emitter.
struct EmitterParams {
	ParticleType type = ParticleType::Normal;

	Vector3 spawnPosition{ 0.0f, 0.0f, 0.0f };
	Vector3 spawnPositionJitter{ 0.1f, 0.0f, 0.1f }; // random offset range added to spawnPosition per particle

	Vector3 velocityMin{ -0.3f, 0.5f, -0.3f };
	Vector3 velocityMax{ 0.3f, 1.5f, 0.3f };

	float lifeTimeMin = 0.6f;
	float lifeTimeMax = 1.2f;

	float scaleStartMin = 0.3f;
	float scaleStartMax = 0.5f;
	float scaleEndMin = 0.0f;
	float scaleEndMax = 0.05f;

	//Vector4 colorStart{ 1.0f, 0.6f, 0.1f, 1.0f };
	//Vector4 colorEnd{ 1.0f, 0.1f, 0.0f, 0.0f };
	Vector4 colorStart{ 1.0f, 1.0f, 1.0f, 1.0f };
	Vector4 colorEnd{ 0.0f, 0.0f, 0.0f, 0.0f };
	float colorVariance = 0.05f; // random +/- jitter applied to colorStart per particle (per channel)

	// Spark-only motion tuning (ignored by Fire).
	Vector3 gravity{ 0.0f, -2.5f, 0.0f };   // constant acceleration, pulls sparks back down
	float turbulenceStrength = 2.0f;        // how hard sparks wiggle sideways
	float turbulenceFrequency = 8.0f;       // how fast the wiggle oscillates
	float drag = 0.5f;                      // velocity damping per second (0 = none)

	bool continuousEmit = true;
	float emitRate = 30.0f;                 // particles/sec when continuousEmit is on
	int emitCountManual = 20;

	bool isActive = true;
};

class ParticleEmitter {
public:
	void Initialize(EngineCommon* engineCommon, const std::string& name, uint32_t maxParticles, const EmitterParams& params);
	void SetTexture(const std::string& textureFilePath);

	void Emit(const Vector3& position, uint32_t count = 1);
	void Update(float deltaTime, const Matrix4x4& billboardMatrix, const Matrix4x4& viewProjection, const std::vector<ParticleField>& fields);
	void Draw();
#ifdef _DEBUG
	void DrawImGui();
#endif

	EmitterParams& GetParams() { return params_; }
	const std::string& GetName() const { return name_; }
	size_t GetAliveCount() const { return particles_.size(); }

	void Serialize(std::ostream& out) const;
private:
	void CreateQuadMesh();
	void ApplyFields(ParticleData& p, float deltaTime, const std::vector<ParticleField>& fields);
	Vector3 ComputeSparkTurbulence(const ParticleData& p, float totalTime) const;

	EngineCommon* engineCommon_ = nullptr;
	std::string name_;
	std::string texturePath_;
	EmitterParams params_;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	D3D12_GPU_DESCRIPTOR_HANDLE textureSrvGPUHandle_{};

	Microsoft::WRL::ComPtr<ID3D12Resource> instancingTransformResource_;
	TransformationMatrix* instancingTransformData_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> instancingColorResource_;
	Vector4* instancingColorData_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;

	std::vector<ParticleData> particles_;
	uint32_t maxParticles_ = 0;

	float emitAccumulator_ = 0.0f;
	float totalTime_ = 0.0f;

	std::mt19937 randomEngine_{ std::random_device{}() };
};

class ParticleManager {
public:
	ParticleManager() = default;
	~ParticleManager() = default;

	void Initialize(EngineCommon* engineCommon);

	// Create a new named emitter. Returns false if the name already exists.
	bool CreateEmitter(const std::string& name, uint32_t maxParticles, const EmitterParams& params, const std::string& textureFilePath = "resources/circle.png");
	ParticleEmitter* GetEmitter(const std::string& name);
	void RemoveEmitter(const std::string& name);

	// Convenience preset: creates "<prefix>_core" (Fire) + "<prefix>_spark" (Spark) emitters.
	void CreateFireEffect(const std::string& prefix, const Vector3& position,
		const std::string& fireTexture = "resources/circle.png", const std::string& sparkTexture="resources/circle.png");

	void Emit(const std::string& emitterName, const Vector3& position, uint32_t count = 1);

	void Update(float deltaTime, const Matrix4x4& billboardMatrix, const Matrix4x4& viewProjection);
	void Draw();

#ifdef _DEBUG
	void DrawImGui();
#endif
	// ---------- Field management (global, affects all emitters) ----------
	size_t AddField(const ParticleField& field);
	void RemoveField(size_t index);
	void ClearFields();
	ParticleField* GetField(size_t index);
	size_t GetFieldCount() const { return fields_.size(); }

	// ---------- Save / Load (plain-text, no external dependency) ----------
	// Saves every emitter + every field to a single file.
	bool SaveAllToFile(const std::string& filePath) const;
	// Clears all current emitters/fields and recreates them from the file.
	bool LoadAllFromFile(const std::string& filePath);

private:
	EngineCommon* engineCommon_ = nullptr;
	std::unordered_map<std::string, ParticleEmitter> emitters_;
	std::vector<ParticleField> fields_;

	char saveLoadPathBuf_[256] = "resources/particles/preset.ini";
};