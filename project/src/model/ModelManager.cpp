#include "ModelManager.h"
#include "LogSystem.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <iostream>

const ModelData& ModelManager::Load(const std::string& directoryPath, const std::string& filename) {
    std::string key = directoryPath + "/" + filename;

    auto it = models_.find(key);
    if (it != models_.end()) {
        return it->second;
    }

    models_[key] = LoadModelWithAssimp(key, directoryPath);
    return models_[key];
}

ModelData ModelManager::LoadModelWithAssimp(const std::string& fullPath, const std::string& directoryPath) {
	Assimp::Importer importer;

	uint32_t flags = aiProcess_Triangulate |
		aiProcess_FlipUVs |
		aiProcess_GenSmoothNormals |
		aiProcess_JoinIdenticalVertices;

	const aiScene* scene = importer.ReadFile(fullPath, flags);

	if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
		assert(false && "Failed to load model using Assimp!");
		return ModelData{};
	}

	ModelData modelData;
	modelData.parts.reserve(scene->mNumMeshes);

	for (unsigned int m = 0; m < scene->mNumMeshes; ++m) {
		aiMesh* mesh = scene->mMeshes[m];
		MeshPart part;

		// 1. read material properties for this submesh
		if (mesh->mMaterialIndex >= 0 && mesh->mMaterialIndex < static_cast<int>(scene->mNumMaterials)) {
			aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

			aiString texturePath;
			if (material->GetTexture(aiTextureType_DIFFUSE, 0, &texturePath) == AI_SUCCESS) {
				part.material.textureFilePath = directoryPath + "/" + texturePath.C_Str();
			}

			aiColor3D diffuseColor(1.0f, 1.0f, 1.0f);
			if (material->Get(AI_MATKEY_COLOR_DIFFUSE, diffuseColor) == AI_SUCCESS) {
				float alpha = 1.0f;
				material->Get(AI_MATKEY_OPACITY, alpha);
				part.material.diffuseColor = { diffuseColor.r, diffuseColor.g, diffuseColor.b, alpha };
			}
		}

		// 2. collect vertices for this submesh
		part.vertices.reserve(mesh->mNumFaces * 3);
		for (unsigned int f = 0; f < mesh->mNumFaces; ++f) {
			const aiFace& face = mesh->mFaces[f];
			if (face.mNumIndices != 3) {
				continue;
			}

			VertexData triangle[3];
			for (unsigned int i = 0; i < 3; ++i) {
				uint32_t index = face.mIndices[i];

				aiVector3D pos = mesh->mVertices[index];
				Vector4 position = { pos.x, pos.y, pos.z, 1.0f };

				Vector3 normal = { 0.0f, 0.0f, 0.0f };
				if (mesh->HasNormals()) {
					aiVector3D norm = mesh->mNormals[index];
					normal = { norm.x, norm.y, norm.z };
				}

				Vector2 texcoord = { 0.0f, 0.0f };
				if (mesh->HasTextureCoords(0)) {
					aiVector3D tex = mesh->mTextureCoords[0][index];
					texcoord = { tex.x, tex.y };
				}

				position.x *= -1.0f;
				normal.x *= -1.0f;

				triangle[i] = { position, texcoord, normal };
			}

			part.vertices.push_back(triangle[2]);
			part.vertices.push_back(triangle[1]);
			part.vertices.push_back(triangle[0]);
		}

		if (!part.vertices.empty()) {
			modelData.parts.push_back(std::move(part));
		}
	}

	return modelData;
}