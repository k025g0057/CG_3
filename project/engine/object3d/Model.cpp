#include "Model.h"
#include "ModelCommon.h"
#include "../base/DirectXManager.h"
#include "../utility/TextureManager.h"
#include <cassert>
#include <cstddef>
#include <fstream>
#include <sstream>

void Model::Initialize(ModelCommon* modelCommon, const std::string& directoryPath,
	const std::string& filename) {
	modelCommon_ = modelCommon;
	modelData_ = LoadObjFile(directoryPath, filename);

	TextureManager* textureManager = TextureManager::GetInstance();
	textureManager->LoadTexture(modelData_.material.textureFilePath);
	modelData_.material.textureIndex = textureManager->GetTextureIndexByFilePath(
		modelData_.material.textureFilePath);

	CreateVertexData();
	CreateMaterial();
}

void Model::Draw() {
	ID3D12GraphicsCommandList* commandList =
		modelCommon_->GetDirectXManager()->GetCommandList();
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(
		0, materialResource_->GetGPUVirtualAddress());
	commandList->SetGraphicsRootDescriptorTable(
		2, TextureManager::GetInstance()->GetSrvHandleGPU(
			modelData_.material.textureIndex));
	commandList->DrawInstanced(
		static_cast<UINT>(modelData_.vertices.size()), 1, 0, 0);
}

void Model::CreateVertexData() {
	DirectXManager* directXManager = modelCommon_->GetDirectXManager();
	const UINT vertexBufferSize = static_cast<UINT>(
		sizeof(VertexData) * modelData_.vertices.size());

	vertexResource_ = directXManager->CreateBufferResource(vertexBufferSize);
	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = vertexBufferSize;
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));
	for (std::size_t index = 0; index < modelData_.vertices.size(); ++index) {
		vertexData_[index] = modelData_.vertices[index];
		// Engine側にあった座標系変換を引き継ぐ。
		vertexData_[index].position.x *= -1.0f;
		vertexData_[index].position.z *= -1.0f;
		vertexData_[index].normal.x *= -1.0f;
		vertexData_[index].normal.z *= -1.0f;
	}
}

void Model::CreateMaterial() {
	DirectXManager* directXManager = modelCommon_->GetDirectXManager();
	materialResource_ = directXManager->CreateBufferResource(sizeof(Material));
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));

	materialData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	// Engine側の既存動作を保つため、ライティングを有効にする。
	materialData_->enableLighting = 1;
	materialData_->padding[0] = 0.0f;
	materialData_->padding[1] = 0.0f;
	materialData_->padding[2] = 0.0f;

	Matrix4x4 identity{};
	for (int index = 0; index < 4; ++index) {
		identity.m[index][index] = 1.0f;
	}
	materialData_->uvTransform = identity;
}

Model::MaterialData Model::LoadMaterialTemplateFile(
	const std::string& directoryPath,
	const std::string& filename) {
	MaterialData materialData;
	std::string line;
	std::ifstream file(directoryPath + "/" + filename);
	assert(file.is_open());

	while (std::getline(file, line)) {
		std::string identifier;
		std::istringstream stream(line);
		stream >> identifier;

		if (identifier == "map_Kd") {
			std::string textureFilename;
			stream >> textureFilename;
			materialData.textureFilePath = directoryPath + "/" + textureFilename;
		}
	}
	return materialData;
}

Model::ModelData Model::LoadObjFile(
	const std::string& directoryPath,
	const std::string& filename) {
	ModelData modelData;
	std::vector<Vector4> positions;
	std::vector<Vector3> normals;
	std::vector<Vector2> texcoords;
	std::string line;

	std::ifstream file(directoryPath + "/" + filename);
	assert(file.is_open());

	while (std::getline(file, line)) {
		std::string identifier;
		std::istringstream stream(line);
		stream >> identifier;

		if (identifier == "mtllib") {
			std::string materialFilename;
			stream >> materialFilename;
			modelData.material = LoadMaterialTemplateFile(directoryPath, materialFilename);
		} else if (identifier == "v") {
			Vector4 position;
			stream >> position.x >> position.y >> position.z;
			position.w = 1.0f;
			positions.push_back(position);
		} else if (identifier == "vt") {
			Vector2 texcoord;
			stream >> texcoord.x >> texcoord.y;
			texcoord.y = 1.0f - texcoord.y;
			texcoords.push_back(texcoord);
		} else if (identifier == "vn") {
			Vector3 normal;
			stream >> normal.x >> normal.y >> normal.z;
			normals.push_back(normal);
		} else if (identifier == "f") {
			VertexData triangle[3];
			for (int32_t faceVertex = 0; faceVertex < 3; ++faceVertex) {
				std::string vertexDefinition;
				stream >> vertexDefinition;
				std::istringstream vertexStream(vertexDefinition);
				uint32_t elementIndices[3];
				for (int32_t element = 0; element < 3; ++element) {
					std::string index;
					std::getline(vertexStream, index, '/');
					elementIndices[element] = static_cast<uint32_t>(std::stoi(index));
				}

				Vector4 position = positions[elementIndices[0] - 1];
				Vector2 texcoord = texcoords[elementIndices[1] - 1];
				Vector3 normal = normals[elementIndices[2] - 1];
				position.x *= -1.0f;
				normal.x *= -1.0f;
				triangle[faceVertex] = { position, texcoord, normal };
			}

			modelData.vertices.push_back(triangle[2]);
			modelData.vertices.push_back(triangle[1]);
			modelData.vertices.push_back(triangle[0]);
		}
	}
	return modelData;
}
