#pragma once

#include <d3d12.h>
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>
#include <wrl.h>
#include "../base/MathTypes.h"

class Object3dCommon;

// シーンごとに生成する3Dオブジェクト。
class Object3d {
public:
	struct VertexData {
		Vector4 position;
		Vector2 texcoord;
		Vector3 normal;
	};

	struct MaterialData {
		std::string textureFilePath;
		uint32_t textureIndex = 0;
	};

	struct ModelData {
		std::vector<VertexData> vertices;
		MaterialData material;
	};

	struct Material {
		Vector4 color;
		int32_t enableLighting;
		float padding[3];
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

	void Initialize(Object3dCommon* object3dCommon);
	void Update(const Matrix4x4& projectionMatrix);
	void Draw();
	const ModelData& GetModelData() const { return modelData_; }
	Material* GetMaterialData() { return materialData_; }
	D3D12_GPU_VIRTUAL_ADDRESS GetMaterialGPUAddress() const {
		return materialResource_->GetGPUVirtualAddress();
	}
	TransformationMatrix* GetTransformationMatrixData() {
		return transformationMatrixData_;
	}
	D3D12_GPU_VIRTUAL_ADDRESS GetTransformationMatrixGPUAddress() const {
		return transformationMatrixResource_->GetGPUVirtualAddress();
	}
	DirectionalLight* GetDirectionalLightData() { return directionalLightData_; }
	D3D12_GPU_VIRTUAL_ADDRESS GetDirectionalLightGPUAddress() const {
		return directionalLightResource_->GetGPUVirtualAddress();
	}

private:
	void CreateVertexData();
	void CreateMaterial();
	void CreateTransformationMatrix();
	void CreateDirectionalLight();
	static MaterialData LoadMaterialTemplateFile(
		const std::string& directoryPath,
		const std::string& filename);
	static ModelData LoadObjFile(
		const std::string& directoryPath,
		const std::string& filename);

	Object3dCommon* object3dCommon_ = nullptr;
	Transform transform_{};
	Transform cameraTransform_{};
	std::chrono::steady_clock::time_point previousUpdateTime_{};
	ModelData modelData_;
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	VertexData* vertexData_ = nullptr;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
	TransformationMatrix* transformationMatrixData_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
	DirectionalLight* directionalLightData_ = nullptr;
};
