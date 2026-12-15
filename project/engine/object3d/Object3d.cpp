#include "Object3d.h"
#include "object3dCommon.h"
#include "../base/DirectXManager.h"
#include "../utility/TextureManager.h"
#include <cassert>
#include <cstddef>
#include <fstream>
#include <sstream>

void Object3d::Initialize(Object3dCommon* object3dCommon) {
	// 引数で受け取ってメンバ変数に記録する。
	this->object3dCommon_ = object3dCommon;

	// Transformの初期値を設定する。
	transform_ = {
		{ 1.0f, 1.0f, 1.0f },
		{ 0.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 0.0f }
	};
	cameraTransform_ = {
		{ 1.0f, 1.0f, 1.0f },
		{ 0.3f, 0.0f, 0.0f },
		{ 0.0f, 4.0f, -10.0f }
	};
	previousUpdateTime_ = std::chrono::steady_clock::now();

	// OBJファイルからモデルデータを読み込む。
	modelData_ = LoadObjFile("resources", "plane.obj");

	// MTLファイルから取得したテクスチャを読み込み、番号を記録する。
	TextureManager* textureManager = TextureManager::GetInstance();
	textureManager->LoadTexture(modelData_.material.textureFilePath);
	modelData_.material.textureIndex = textureManager->GetTextureIndexByFilePath(
		modelData_.material.textureFilePath);

	CreateVertexData();
	CreateMaterial();
	CreateTransformationMatrix();
	CreateDirectionalLight();
}

void Object3d::Update(const Matrix4x4& projectionMatrix) {
	const auto now = std::chrono::steady_clock::now();
	const float deltaTime = std::chrono::duration<float>(
		now - previousUpdateTime_).count();
	previousUpdateTime_ = now;

	// 中央のモデルをY軸周りに回転させる（1ラジアン/秒）。
	transform_.rotate.y += deltaTime;
	if (transform_.rotate.y >= 2.0f * 3.14159265f) {
		transform_.rotate.y -= 2.0f * 3.14159265f;
	}

	const Matrix4x4 worldMatrix = MakeAffineMatrix(
		transform_.scale, transform_.rotate, transform_.translate);
	const Matrix4x4 cameraMatrix = MakeAffineMatrix(
		cameraTransform_.scale, cameraTransform_.rotate, cameraTransform_.translate);
	const Matrix4x4 viewMatrix = Inverse(cameraMatrix);

	transformationMatrixData_->WVP =
		Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));
	transformationMatrixData_->World = worldMatrix;
}

void Object3d::Draw() {
	ID3D12GraphicsCommandList* commandList =
		object3dCommon_->GetDirectXManager()->GetCommandList();
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(
		0, materialResource_->GetGPUVirtualAddress());
	commandList->SetGraphicsRootConstantBufferView(
		1, transformationMatrixResource_->GetGPUVirtualAddress());
	commandList->SetGraphicsRootDescriptorTable(
		2, TextureManager::GetInstance()->GetSrvHandleGPU(
			modelData_.material.textureIndex));
	commandList->SetGraphicsRootConstantBufferView(
		3, directionalLightResource_->GetGPUVirtualAddress());
	commandList->DrawInstanced(
		static_cast<UINT>(modelData_.vertices.size()), 1, 0, 0);
}

void Object3d::CreateVertexData() {
	DirectXManager* directXManager = object3dCommon_->GetDirectXManager();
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

void Object3d::CreateMaterial() {
	DirectXManager* directXManager = object3dCommon_->GetDirectXManager();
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

void Object3d::CreateTransformationMatrix() {
	DirectXManager* directXManager = object3dCommon_->GetDirectXManager();
	transformationMatrixResource_ = directXManager->CreateBufferResource(
		sizeof(TransformationMatrix));
	transformationMatrixResource_->Map(
		0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));

	Matrix4x4 identity{};
	for (int index = 0; index < 4; ++index) {
		identity.m[index][index] = 1.0f;
	}
	transformationMatrixData_->WVP = identity;
	transformationMatrixData_->World = identity;
}

void Object3d::CreateDirectionalLight() {
	DirectXManager* directXManager = object3dCommon_->GetDirectXManager();
	directionalLightResource_ = directXManager->CreateBufferResource(
		sizeof(DirectionalLight));
	directionalLightResource_->Map(
		0, nullptr, reinterpret_cast<void**>(&directionalLightData_));

	// 既存Engineの平行光源の初期値を引き継ぐ。
	directionalLightData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	directionalLightData_->direction = { 0.0f, -1.0f, 0.0f };
	directionalLightData_->intensity = 2.0f;
}

Object3d::MaterialData Object3d::LoadMaterialTemplateFile(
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

Object3d::ModelData Object3d::LoadObjFile(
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
