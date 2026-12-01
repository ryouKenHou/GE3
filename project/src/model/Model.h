#pragma once

#include "EngineCommon.h"
#include "ModelManager.h"

class Model {
private:
	struct PartsData{
		Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource;
		D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};
		VertexData* vertexData = nullptr;
		uint32_t vertexCount = 0;
		
		D3D12_GPU_DESCRIPTOR_HANDLE textureSrvGPUHandle{};		
		
		D3D12_INDEX_BUFFER_VIEW indexBufferView{};
		Microsoft::WRL::ComPtr<ID3D12Resource> indexResource = nullptr;
		uint32_t indexCount = 0;

		Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;
		Material* materialData = nullptr;
		Material defaultMaterial = { {1.0f, 1.0f, 1.0f, 1.0f}, 1 };
	};
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource;
	
	ModelData modelData;
	std::vector<PartsData> modelParts_;

	EngineCommon* engineCommon_ = nullptr;	

	PSOType psoType_ = PSOType::Transparent3D;

	// Shared draw path: binds the mesh (vertex/index buffer + texture) and issues the draw call,
	// using caller-supplied CBV addresses for material/WVP so each instance can have its own transform.
	void DrawInternal(const std::vector<D3D12_GPU_VIRTUAL_ADDRESS>& materialGPUAddresses, D3D12_GPU_VIRTUAL_ADDRESS wvpGPUAddress);

public:
	TransformationMatrix* wvpData = nullptr;
	Material* materialData_ = nullptr;

	void Initialize(EngineCommon* engineCommon);
	void LoadModel(const std::string& directoryPath, const std::string& filename);
	void UsingTemplateModel(int type);

	// Standalone draw: uses this Model's own internal material/WVP buffers (single-instance usage)
	void Draw();

	// Instanced draw: an Object3D (or any owner) supplies its own material/WVP CBV addresses,
	// so multiple instances can share this Model's mesh/texture while keeping separate transforms.
	void DrawWithTransform(D3D12_GPU_VIRTUAL_ADDRESS materialGPUAddress, D3D12_GPU_VIRTUAL_ADDRESS wvpGPUAddress) {
		DrawInternal(std::vector<D3D12_GPU_VIRTUAL_ADDRESS>(modelParts_.size(), materialGPUAddress), wvpGPUAddress);
	}

	// Per-submesh override: pass one CBV address per part so each GameObject can tint
	// individual submeshes independently.
	void DrawWithTransform(const std::vector<D3D12_GPU_VIRTUAL_ADDRESS>& materialGPUAddresses, D3D12_GPU_VIRTUAL_ADDRESS wvpGPUAddress) {
		DrawInternal(materialGPUAddresses, wvpGPUAddress);
	}

	D3D12_GPU_DESCRIPTOR_HANDLE GetTextureSRVHandle() const { return modelParts_.back().textureSrvGPUHandle; }

	void SetEnableLighting(bool enable) {
		if (materialData_) {
			materialData_->enableLighting = enable ? 1 : 0;
		}
	}

	void SetTexture(const std::string& textureFilePath) {
		DescriptorHandle texHandle = engineCommon_->GetTextureManager().Load(
			textureFilePath,
			engineCommon_->GetDevice(),
			engineCommon_->GetCommandList(),
			engineCommon_->GetSRVAllocator()
		);
		modelParts_.back().textureSrvGPUHandle = texHandle.gpuHandle;
	}

	const Material& GetMaterial() const {
		return *materialData_;
	}

	const Material& GetPartDefaultMaterial(size_t partIndex) const {
		if (partIndex < modelParts_.size()) {
			return modelParts_[partIndex].defaultMaterial;
		}
		else {
			static Material defaultMaterial = { {1.0f, 1.0f, 1.0f, 1.0f}, 1 };
			return defaultMaterial;
		}
	}

	const size_t GetPartCount() const {
		return modelParts_.size();
	}

	void SetPSOType(PSOType psoType) {
		psoType_ = psoType;
	}
};