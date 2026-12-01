#include "ParticleManager.h"
#include "EngineCommon.h"

#ifdef _DEBUG
#include "../../externals/imgui/imgui/imgui.h"
#endif

// =====================================================================
// ParticleEmitter
// =====================================================================

void ParticleEmitter::Initialize(EngineCommon* engineCommon, const std::string& name, uint32_t maxParticles, const EmitterParams& params) {
	engineCommon_ = engineCommon;
	name_ = name;
	maxParticles_ = maxParticles;
	params_ = params;

	CreateQuadMesh();

	instancingTransformResource_ = CreateBufferResource(engineCommon_->GetDevice(), sizeof(TransformationMatrix) * maxParticles_);
	instancingTransformResource_->Map(0, nullptr, reinterpret_cast<void**>(&instancingTransformData_));
	for (uint32_t i = 0; i < maxParticles_; ++i) {
		instancingTransformData_[i] = { Matrix4x4::Identity(), Matrix4x4::Identity() };
	}

	instancingColorResource_ = CreateBufferResource(engineCommon_->GetDevice(), sizeof(Vector4) * maxParticles_);
	instancingColorResource_->Map(0, nullptr, reinterpret_cast<void**>(&instancingColorData_));
	for (uint32_t i = 0; i < maxParticles_; ++i) {
		instancingColorData_[i] = { 1.0f, 1.0f, 1.0f, 1.0f };
	}

	materialResource_ = CreateBufferResource(engineCommon_->GetDevice(), sizeof(Material));
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
	*materialData_ = { {1.0f, 1.0f, 1.0f, 1.0f}, 0 };
	materialData_->uvTransform = Matrix4x4::Identity();

	particles_.reserve(maxParticles_);
}

void ParticleEmitter::CreateQuadMesh() {
	VertexData quad[6] = {
		{ {-0.5f,  0.5f, 0.0f, 1.0f}, {0.0f, 0.0f}, {0.0f, 0.0f, 1.0f} },
		{ { 0.5f,  0.5f, 0.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f, 1.0f} },
		{ {-0.5f, -0.5f, 0.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, 1.0f} },

		{ {-0.5f, -0.5f, 0.0f, 1.0f}, {0.0f, 1.0f}, {0.0f, 0.0f, 1.0f} },
		{ { 0.5f,  0.5f, 0.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f, 1.0f} },
		{ { 0.5f, -0.5f, 0.0f, 1.0f}, {1.0f, 1.0f}, {0.0f, 0.0f, 1.0f} },
	};

	vertexResource_ = CreateBufferResource(engineCommon_->GetDevice(), sizeof(quad));

	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(quad);
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	VertexData* mapped = nullptr;
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&mapped));
	std::memcpy(mapped, quad, sizeof(quad));
	vertexResource_->Unmap(0, nullptr);
}

void ParticleEmitter::SetTexture(const std::string& textureFilePath = "resources/circle.png") {
	texturePath_ = textureFilePath;
	DescriptorHandle texHandle = engineCommon_->GetTextureManager().Load(
		textureFilePath,
		engineCommon_->GetDevice(),
		engineCommon_->GetCommandList(),
		engineCommon_->GetSRVAllocator()
	);
	textureSrvGPUHandle_ = texHandle.gpuHandle;
}

void ParticleEmitter::Emit(const Vector3& position, uint32_t count) {
	std::uniform_real_distribution<float> distVelX(params_.velocityMin.x, params_.velocityMax.x);
	std::uniform_real_distribution<float> distVelY(params_.velocityMin.y, params_.velocityMax.y);
	std::uniform_real_distribution<float> distVelZ(params_.velocityMin.z, params_.velocityMax.z);
	std::uniform_real_distribution<float> distLife(params_.lifeTimeMin, params_.lifeTimeMax);
	std::uniform_real_distribution<float> distScaleStart(params_.scaleStartMin, params_.scaleStartMax);
	std::uniform_real_distribution<float> distScaleEnd(params_.scaleEndMin, params_.scaleEndMax);
	std::uniform_real_distribution<float> distJitterX(-params_.spawnPositionJitter.x, params_.spawnPositionJitter.x);
	std::uniform_real_distribution<float> distJitterY(-params_.spawnPositionJitter.y, params_.spawnPositionJitter.y);
	std::uniform_real_distribution<float> distJitterZ(-params_.spawnPositionJitter.z, params_.spawnPositionJitter.z);
	std::uniform_real_distribution<float> distColorVar(-params_.colorVariance, params_.colorVariance);
	std::uniform_real_distribution<float> distPhase(0.0f, 6.2831853f); // 0..2pi

	for (uint32_t i = 0; i < count; ++i) {
		if (particles_.size() >= maxParticles_) {
			break;
		}

		ParticleData p{};
		p.position = position + Vector3(distJitterX(randomEngine_), distJitterY(randomEngine_), distJitterZ(randomEngine_));
		p.velocity = { distVelX(randomEngine_), distVelY(randomEngine_), distVelZ(randomEngine_) };
		p.lifeTime = distLife(randomEngine_);
		p.currentTime = 0.0f;
		p.scaleStart = distScaleStart(randomEngine_);
		p.scaleEnd = distScaleEnd(randomEngine_);
		p.turbulencePhase = distPhase(randomEngine_);

		p.colorStart = {
			std::clamp(params_.colorStart.x + distColorVar(randomEngine_), 0.0f, 1.0f),
			std::clamp(params_.colorStart.y + distColorVar(randomEngine_), 0.0f, 1.0f),
			std::clamp(params_.colorStart.z + distColorVar(randomEngine_), 0.0f, 1.0f),
			params_.colorStart.w
		};
		p.colorEnd = params_.colorEnd;

		particles_.push_back(p);
	}
}

Vector3 ParticleEmitter::ComputeSparkTurbulence(const ParticleData& p, float totalTime) const {
	// Cheap sinusoidal jitter per-axis, phase-shifted per particle so sparks don't move in sync.
	float t = (totalTime + p.turbulencePhase) * params_.turbulenceFrequency;
	return Vector3(
		std::sin(t) * params_.turbulenceStrength,
		std::sin(t * 1.3f + 1.0f) * params_.turbulenceStrength * 0.5f,
		std::cos(t * 0.7f) * params_.turbulenceStrength
	);
}

void ParticleEmitter::ApplyFields(ParticleData& p, float deltaTime, const std::vector<ParticleField>& fields) {
	for (const auto& field : fields) {
		if (!field.enabled || !field.area.Contains(p.position)) {
			continue;
		}
		p.velocity = p.velocity + field.direction.Normalized() * (field.strength * deltaTime);
	}
}

void ParticleEmitter::Update(float deltaTime, const Matrix4x4& billboardMatrix, const Matrix4x4& viewProjection, const std::vector<ParticleField>& fields) {
	totalTime_ += deltaTime;

	if (params_.continuousEmit) {
		emitAccumulator_ += params_.emitRate * deltaTime;
		uint32_t toEmit = static_cast<uint32_t>(emitAccumulator_);
		if (toEmit > 0) {
			Emit(params_.spawnPosition, toEmit);
			emitAccumulator_ -= static_cast<float>(toEmit);
		}
	}

	for (size_t i = 0; i < particles_.size(); /* no auto-increment */) {
		ParticleData& p = particles_[i];
		p.currentTime += deltaTime;

		if (p.currentTime >= p.lifeTime) {
			p = particles_.back();
			particles_.pop_back();
			continue;
		}

		ApplyFields(p, deltaTime, fields);

		if (params_.type == ParticleType::Turbulence) {
			// Real sparks: shoot out, get pulled down by gravity, and wiggle erratically.
			p.velocity = p.velocity + params_.gravity * deltaTime;
			Vector3 turbulence = ComputeSparkTurbulence(p, totalTime_);
			p.position = p.position + (p.velocity + turbulence) * deltaTime;

			// Drag slows sparks down over time so they don't fly forever.
			float dragFactor = max(0.0f, 1.0f - params_.drag * deltaTime);
			p.velocity = p.velocity * dragFactor;
		}
		else {
			// Fire: smooth, slow rise with no erratic jitter.
			p.position = p.position + p.velocity * deltaTime;
		}

		float lifeFactor = p.currentTime / p.lifeTime; // 0 -> 1 over the particle's life

		// Interpolate scale start->end (e.g. big puff that shrinks to nothing).
		float scale = p.scaleStart + (p.scaleEnd - p.scaleStart) * lifeFactor;

		// Interpolate color start->end (e.g. bright orange fading to dark red/transparent).
		Vector4 color = p.colorStart + (p.colorEnd - p.colorStart) * lifeFactor;
		instancingColorData_[i] = color;

		Matrix4x4 scaleMatrix = Matrix4x4::MakeScaleMatrix({ scale, scale, scale });
		Matrix4x4 translateMatrix = Matrix4x4::MakeTranslateMatrix(p.position);
		Matrix4x4 world = scaleMatrix * billboardMatrix * translateMatrix;
		Matrix4x4 wvp = world * viewProjection;

		instancingTransformData_[i].World = world;
		instancingTransformData_[i].WVP = wvp;

		++i;
	}
}

void ParticleEmitter::Draw() {
	if (particles_.empty()) {
		return;
	}

	auto* cmdList = engineCommon_->GetCommandList();
	cmdList->SetGraphicsRootSignature(engineCommon_->GetPSOManager().GetRootSignature(rootSignatureType::Particle));
	cmdList->SetPipelineState(engineCommon_->GetPSOManager().GetPSO(PSOType::Particle));

	cmdList->IASetVertexBuffers(0, 1, &vertexBufferView_);
	cmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	cmdList->SetGraphicsRootShaderResourceView(0, instancingTransformResource_->GetGPUVirtualAddress());
	cmdList->SetGraphicsRootShaderResourceView(1, instancingColorResource_->GetGPUVirtualAddress());
	cmdList->SetGraphicsRootConstantBufferView(2, materialResource_->GetGPUVirtualAddress());
	cmdList->SetGraphicsRootDescriptorTable(3, textureSrvGPUHandle_);
	cmdList->SetGraphicsRootConstantBufferView(4, engineCommon_->GetDirectionalLightResource()->GetGPUVirtualAddress());

	cmdList->DrawInstanced(6, static_cast<UINT>(particles_.size()), 0, 0);
}

void ParticleEmitter::DrawImGui() {
#ifdef _DEBUG
	ImGui::PushID(name_.c_str());
	if (ImGui::TreeNode(name_.c_str())) {
		ImGui::Text("Alive: %zu / %u", particles_.size(), maxParticles_);
		if (ImGui::Button("REMOVE")) {
			params_.isActive = false;
		}

		int typeIdx = static_cast<int>(params_.type);
		const char* items[] = { "Normal", "Turbulence" };
		if (ImGui::Combo("Type", &typeIdx, items, IM_ARRAYSIZE(items))) {
			params_.type = static_cast<ParticleType>(typeIdx);
		}

		ImGui::DragFloat3("Spawn Position", &params_.spawnPosition.x, 0.1f);
		ImGui::DragFloat3("Spawn Jitter", &params_.spawnPositionJitter.x, 0.01f, 0.0f, 10.0f);

		ImGui::DragFloat3("Velocity Min", &params_.velocityMin.x, 0.05f);
		ImGui::DragFloat3("Velocity Max", &params_.velocityMax.x, 0.05f);

		ImGui::DragFloat("Life Time Min", &params_.lifeTimeMin, 0.05f, 0.01f, 60.0f);
		ImGui::DragFloat("Life Time Max", &params_.lifeTimeMax, 0.05f, params_.lifeTimeMin, 60.0f);

		ImGui::Separator();
		ImGui::Text("Scale (start -> end)");
		ImGui::DragFloat("Scale Start Min", &params_.scaleStartMin, 0.01f, 0.0f, 10.0f);
		ImGui::DragFloat("Scale Start Max", &params_.scaleStartMax, 0.01f, params_.scaleStartMin, 10.0f);
		ImGui::DragFloat("Scale End Min", &params_.scaleEndMin, 0.01f, 0.0f, 10.0f);
		ImGui::DragFloat("Scale End Max", &params_.scaleEndMax, 0.01f, params_.scaleEndMin, 10.0f);

		ImGui::Separator();
		ImGui::Text("Color (start -> end)");
		ImGui::ColorEdit4("Color Start", &params_.colorStart.x);
		ImGui::ColorEdit4("Color End", &params_.colorEnd.x);
		ImGui::DragFloat("Color Variance", &params_.colorVariance, 0.01f, 0.0f, 1.0f);

		if (params_.type == ParticleType::Turbulence) {
			ImGui::Separator();
			ImGui::Text("Spark Motion");
			ImGui::DragFloat3("Gravity", &params_.gravity.x, 0.1f);
			ImGui::DragFloat("Turbulence Strength", &params_.turbulenceStrength, 0.1f, 0.0f, 50.0f);
			ImGui::DragFloat("Turbulence Frequency", &params_.turbulenceFrequency, 0.1f, 0.0f, 50.0f);
			ImGui::DragFloat("Drag", &params_.drag, 0.05f, 0.0f, 10.0f);
		}

		ImGui::Separator();
		ImGui::Checkbox("Continuous Emit", &params_.continuousEmit);
		ImGui::DragFloat("Emit Rate (per sec)", &params_.emitRate, 0.5f, 0.0f, 2000.0f);
		ImGui::SliderInt("Manual Emit Count", &params_.emitCountManual, 1, 200);
		if (ImGui::Button("Emit Now")) {
			Emit(params_.spawnPosition, static_cast<uint32_t>(params_.emitCountManual));
		}
		ImGui::SameLine();
		if (ImGui::Button("Clear All")) {
			particles_.clear();
		}

		ImGui::TreePop();
	}
	ImGui::PopID();
#endif
}

void ParticleEmitter::Serialize(std::ostream& out) const {
	out << "[Emitter]\n";
	out << "name=" << name_ << "\n";
	out << "texture=" << texturePath_ << "\n";
	out << "maxParticles=" << maxParticles_ << "\n";
	out << "type=" << static_cast<int>(params_.type) << "\n";
	out << "spawnPosition=" << StrHelper::ToStr(params_.spawnPosition) << "\n";
	out << "spawnPositionJitter=" << StrHelper::ToStr(params_.spawnPositionJitter) << "\n";
	out << "velocityMin=" << StrHelper::ToStr(params_.velocityMin) << "\n";
	out << "velocityMax=" << StrHelper::ToStr(params_.velocityMax) << "\n";
	out << "lifeTimeMin=" << params_.lifeTimeMin << "\n";
	out << "lifeTimeMax=" << params_.lifeTimeMax << "\n";
	out << "scaleStartMin=" << params_.scaleStartMin << "\n";
	out << "scaleStartMax=" << params_.scaleStartMax << "\n";
	out << "scaleEndMin=" << params_.scaleEndMin << "\n";
	out << "scaleEndMax=" << params_.scaleEndMax << "\n";
	out << "colorStart=" << StrHelper::ToStr(params_.colorStart) << "\n";
	out << "colorEnd=" << StrHelper::ToStr(params_.colorEnd) << "\n";
	out << "colorVariance=" << params_.colorVariance << "\n";
	out << "gravity=" << StrHelper::ToStr(params_.gravity) << "\n";
	out << "turbulenceStrength=" << params_.turbulenceStrength << "\n";
	out << "turbulenceFrequency=" << params_.turbulenceFrequency << "\n";
	out << "drag=" << params_.drag << "\n";
	out << "continuousEmit=" << (params_.continuousEmit ? 1 : 0) << "\n";
	out << "emitRate=" << params_.emitRate << "\n";
	out << "emitCountManual=" << params_.emitCountManual << "\n";
	out << "isActive=" << (params_.isActive ? 1 : 0) << "\n";
	out << "\n"; // blank line separates blocks
}

// =====================================================================
// ParticleManager
// =====================================================================

void ParticleManager::Initialize(EngineCommon* engineCommon) {
	engineCommon_ = engineCommon;
}

bool ParticleManager::CreateEmitter(const std::string& name, uint32_t maxParticles, const EmitterParams& params, const std::string& textureFilePath) {
	std::string uniqueName = name;
	if (emitters_.find(uniqueName) != emitters_.end()) {
		uniqueName = uniqueName + "_" + std::to_string(emitters_.size());
	}

	ParticleEmitter emitter;
	emitter.Initialize(engineCommon_, uniqueName, maxParticles, params);
	emitter.SetTexture(textureFilePath);

	emitters_.emplace(uniqueName, std::move(emitter));
	return true;
}

ParticleEmitter* ParticleManager::GetEmitter(const std::string& name) {
	auto it = emitters_.find(name);
	return (it != emitters_.end()) ? &it->second : nullptr;
}

void ParticleManager::RemoveEmitter(const std::string& name) {
	emitters_.erase(name);
}

void ParticleManager::CreateFireEffect(const std::string& prefix, const Vector3& position,
	const std::string& fireTexture, const std::string& sparkTexture) {

	// ---- Fire core: big, slow-rising soft blobs that fade out ----
	EmitterParams fireParams{};
	fireParams.type = ParticleType::Normal;
	fireParams.spawnPosition = position;
	fireParams.spawnPositionJitter = { 0.15f, 0.0f, 0.15f };
	fireParams.velocityMin = { -0.1f, 0.6f, -0.1f };
	fireParams.velocityMax = { 0.1f, 1.2f, 0.1f };
	fireParams.lifeTimeMin = 0.6f;
	fireParams.lifeTimeMax = 1.0f;
	fireParams.scaleStartMin = 0.4f;
	fireParams.scaleStartMax = 0.7f;
	fireParams.scaleEndMin = 0.0f;
	fireParams.scaleEndMax = 0.05f;
	fireParams.colorStart = { 1.0f, 0.65f, 0.1f, 1.0f }; // bright orange
	fireParams.colorEnd = { 0.6f, 0.05f, 0.0f, 0.0f };   // fades to dark red / transparent
	fireParams.colorVariance = 0.08f;
	fireParams.continuousEmit = true;
	fireParams.emitRate = 40.0f;

	CreateEmitter(prefix + "_core", 256, fireParams, fireTexture);

	// ---- Spark: small, fast, erratic embers thrown from the fire ----
	EmitterParams sparkParams{};
	sparkParams.type = ParticleType::Turbulence;
	sparkParams.spawnPosition = position;
	sparkParams.spawnPositionJitter = { 0.1f, 0.0f, 0.1f };
	sparkParams.velocityMin = { -1.5f, 1.5f, -1.5f };
	sparkParams.velocityMax = { 1.5f, 3.5f, 1.5f };
	sparkParams.lifeTimeMin = 0.3f;
	sparkParams.lifeTimeMax = 0.8f;
	sparkParams.scaleStartMin = 0.04f;
	sparkParams.scaleStartMax = 0.08f;
	sparkParams.scaleEndMin = 0.0f;
	sparkParams.scaleEndMax = 0.01f;
	sparkParams.colorStart = { 1.0f, 0.9f, 0.4f, 1.0f };  // bright yellow-white
	sparkParams.colorEnd = { 1.0f, 0.2f, 0.0f, 0.0f };    // fades to red / transparent
	sparkParams.colorVariance = 0.05f;
	sparkParams.gravity = { 0.0f, -4.0f, 0.0f };
	sparkParams.turbulenceStrength = 1.5f;
	sparkParams.turbulenceFrequency = 10.0f;
	sparkParams.drag = 1.0f;
	sparkParams.continuousEmit = true;
	sparkParams.emitRate = 60.0f;

	CreateEmitter(prefix + "_spark", 512, sparkParams, sparkTexture);
}

void ParticleManager::Emit(const std::string& emitterName, const Vector3& position, uint32_t count) {
	if (auto* emitter = GetEmitter(emitterName)) {
		emitter->Emit(position, count);
	}
}

void ParticleManager::Update(float deltaTime, const Matrix4x4& billboardMatrix, const Matrix4x4& viewProjection) {
	for (auto& [name, emitter] : emitters_) {		
		emitter.Update(deltaTime, billboardMatrix, viewProjection, fields_);
	}

	// remove dead emitters
	for (auto it = emitters_.begin(); it != emitters_.end(); ) {
		if (it->second.GetParams().isActive == false) {
			it = emitters_.erase(it); // 削除して、次の要素のイテレータを受け取る
		}
		else {
			++it;
		}
	}
}

void ParticleManager::Draw() {
	for (auto& [name, emitter] : emitters_) {
		emitter.Draw();
	}
}

void ParticleManager::DrawImGui() {
#ifdef _DEBUG
	ImGui::Begin("Particle Editor");

	ImGui::Text("Emitters: %zu", emitters_.size());
	if (ImGui::Button("Add Emitter")) {
		EmitterParams p;
		CreateEmitter("emitter" + std::to_string(emitters_.size()), 256, p);
	}
	// ---------- Save / Load ----------
	ImGui::InputText("File Path", saveLoadPathBuf_, sizeof(saveLoadPathBuf_));
	if (ImGui::Button("Save All")) {
		if (!SaveAllToFile(saveLoadPathBuf_)) {
			ImGui::OpenPopup("SaveFailed");
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Clear and Load")) {
		// Reset current state before loading.
		for (auto& [name, emitter] : emitters_) {
			emitter.GetParams().isActive = false; // Mark for removal
		}
		fields_.clear();

		// load
		if (!LoadAllFromFile(saveLoadPathBuf_)) {
			ImGui::OpenPopup("LoadFailed");
		}
	}

	ImGui::SameLine();
	if (ImGui::Button("Load new")) {
		// load
		if (!LoadAllFromFile(saveLoadPathBuf_)) {
			ImGui::OpenPopup("LoadFailed");
		}
	}

	if (ImGui::BeginPopup("SaveFailed")) {
		ImGui::Text("Failed to open file for writing.");
		ImGui::EndPopup();
	}
	if (ImGui::BeginPopup("LoadFailed")) {
		ImGui::Text("Failed to open file for reading.");
		ImGui::EndPopup();
	}

	ImGui::Separator();

	ImGui::Separator();

	for (auto& [name, emitter] : emitters_) {
		emitter.DrawImGui();
	}

	ImGui::Separator();
	if (ImGui::CollapsingHeader("Fields")) {
		if (ImGui::Button("Add Gravity Field")) {
			ParticleField f{};
			f.type = FieldType::Gravity;
			f.direction = { 0.0f, -1.0f, 0.0f };
			f.strength = 9.8f;
			f.area = { {-5.0f, -5.0f, -5.0f}, {5.0f, 5.0f, 5.0f} };
			AddField(f);
		}
		ImGui::SameLine();
		if (ImGui::Button("Add Acceleration Field")) {
			ParticleField f{};
			f.type = FieldType::Acceleration;
			f.direction = { 1.0f, 0.0f, 0.0f };
			f.strength = 2.0f;
			f.area = { {-5.0f, -5.0f, -5.0f}, {5.0f, 5.0f, 5.0f} };
			AddField(f);
		}

		for (size_t i = 0; i < fields_.size(); ++i) {
			ParticleField& f = fields_[i];
			ImGui::PushID(static_cast<int>(i));

			const char* typeLabel = (f.type == FieldType::Gravity) ? "Gravity" : "Acceleration";
			if (ImGui::TreeNode(typeLabel)) {
				ImGui::Checkbox("Enabled", &f.enabled);

				int typeIdx = static_cast<int>(f.type);
				const char* items[] = { "Gravity", "Acceleration" };
				if (ImGui::Combo("Type", &typeIdx, items, IM_ARRAYSIZE(items))) {
					f.type = static_cast<FieldType>(typeIdx);
				}

				ImGui::DragFloat3("Direction", &f.direction.x, 0.05f);
				ImGui::DragFloat("Strength", &f.strength, 0.1f);
				ImGui::DragFloat3("Area Min", &f.area.min.x, 0.1f);
				ImGui::DragFloat3("Area Max", &f.area.max.x, 0.1f);

				if (ImGui::Button("Remove Field")) {
					ImGui::TreePop();
					ImGui::PopID();
					RemoveField(i);
					break;
				}

				ImGui::TreePop();
			}
			ImGui::PopID();
		}
	}

	ImGui::End();
#endif
}

size_t ParticleManager::AddField(const ParticleField& field) {
	fields_.push_back(field);
	return fields_.size() - 1;
}

void ParticleManager::RemoveField(size_t index) {
	if (index < fields_.size()) {
		fields_.erase(fields_.begin() + index);
	}
}

void ParticleManager::ClearFields() {
	fields_.clear();
}

ParticleField* ParticleManager::GetField(size_t index) {
	if (index < fields_.size()) {
		return &fields_[index];
	}
	return nullptr;
}

bool ParticleManager::SaveAllToFile(const std::string& filePath) const {
	std::ofstream out(filePath, std::ios::out | std::ios::trunc);
	if (!out.is_open()) {
		return false;
	}

	for (const auto& [name, emitter] : emitters_) {
		emitter.Serialize(out);
	}

	for (const auto& field : fields_) {
		out << "[Field]\n";
		out << "type=" << static_cast<int>(field.type) << "\n";
		out << "enabled=" << (field.enabled ? 1 : 0) << "\n";
		out << "direction=" << StrHelper::ToStr(field.direction) << "\n";
		out << "strength=" << field.strength << "\n";
		out << "areaMin=" << StrHelper::ToStr(field.area.min) << "\n";
		out << "areaMax=" << StrHelper::ToStr(field.area.max) << "\n";
		out << "\n";
	}

	return true;
}

bool ParticleManager::LoadAllFromFile(const std::string& filePath) {
	std::ifstream in(filePath);
	if (!in.is_open()) {
		return false;
	}

	enum class Section { None, Emitter, Field };
	Section section = Section::None;

	std::string name;
	std::string texture;
	uint32_t maxParticles = 256;
	EmitterParams params{};

	ParticleField field{};

	auto flushEmitter = [&]() {
		if (!name.empty()) {
			CreateEmitter(name, maxParticles, params, texture.empty() ? "resources/circle.png" : texture);
		}
		name.clear();
		texture.clear();
		maxParticles = 256;
		params = EmitterParams{};
		};

	auto flushField = [&]() {
		if (section == Section::Field) {
			AddField(field);
		}
		field = ParticleField{};
		};

	std::string line;
	while (std::getline(in, line)) {
		// Strip trailing \r in case the file has CRLF line endings.
		if (!line.empty() && line.back() == '\r') {
			line.pop_back();
		}

		if (line.empty()) {
			continue;
		}

		if (line == "[Emitter]") {
			flushEmitter();
			flushField();
			section = Section::Emitter;
			continue;
		}
		if (line == "[Field]") {
			flushEmitter();
			flushField();
			section = Section::Field;
			continue;
		}

		std::string key, value;
		if (!StrHelper::SplitKeyValue(line, key, value)) {
			continue;
		}

		if (section == Section::Emitter) {
			if (key == "name") name = value;
			else if (key == "texture") texture = value;
			else if (key == "maxParticles") maxParticles = static_cast<uint32_t>(std::stoul(value));
			else if (key == "type") params.type = static_cast<ParticleType>(std::stoi(value));
			else if (key == "spawnPosition") params.spawnPosition = StrHelper::ParseVector3(value);
			else if (key == "spawnPositionJitter") params.spawnPositionJitter = StrHelper::ParseVector3(value);
			else if (key == "velocityMin") params.velocityMin = StrHelper::ParseVector3(value);
			else if (key == "velocityMax") params.velocityMax = StrHelper::ParseVector3(value);
			else if (key == "lifeTimeMin") params.lifeTimeMin = std::stof(value);
			else if (key == "lifeTimeMax") params.lifeTimeMax = std::stof(value);
			else if (key == "scaleStartMin") params.scaleStartMin = std::stof(value);
			else if (key == "scaleStartMax") params.scaleStartMax = std::stof(value);
			else if (key == "scaleEndMin") params.scaleEndMin = std::stof(value);
			else if (key == "scaleEndMax") params.scaleEndMax = std::stof(value);
			else if (key == "colorStart") params.colorStart = StrHelper::ParseVector4(value);
			else if (key == "colorEnd") params.colorEnd = StrHelper::ParseVector4(value);
			else if (key == "colorVariance") params.colorVariance = std::stof(value);
			else if (key == "gravity") params.gravity = StrHelper::ParseVector3(value);
			else if (key == "turbulenceStrength") params.turbulenceStrength = std::stof(value);
			else if (key == "turbulenceFrequency") params.turbulenceFrequency = std::stof(value);
			else if (key == "drag") params.drag = std::stof(value);
			else if (key == "continuousEmit") params.continuousEmit = (std::stoi(value) != 0);
			else if (key == "emitRate") params.emitRate = std::stof(value);
			else if (key == "emitCountManual") params.emitCountManual = std::stoi(value);
			else if (key == "isActive") params.isActive = (std::stoi(value) != 0);
		}
		else if (section == Section::Field) {
			if (key == "type") field.type = static_cast<FieldType>(std::stoi(value));
			else if (key == "enabled") field.enabled = (std::stoi(value) != 0);
			else if (key == "direction") field.direction = StrHelper::ParseVector3(value);
			else if (key == "strength") field.strength = std::stof(value);
			else if (key == "areaMin") field.area.min = StrHelper::ParseVector3(value);
			else if (key == "areaMax") field.area.max = StrHelper::ParseVector3(value);
		}
	}

	// Flush the last pending block (file doesn't necessarily end with a blank line).
	flushEmitter();
	flushField();

	return true;
}