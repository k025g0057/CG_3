#pragma once

#include <d3d12.h>
#include <cstdint>
#include <string>
#include <vector>
#include <wrl.h>
#include "../base/MathTypes.h"

class ModelCommon;

// 3Dモデルの形状と材質を共有する。
class Model {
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

	void Initialize(ModelCommon* modelCommon, const std::string& directoryPath,
		const std::string& filename);
	void Draw();
	Material* GetMaterialData() { return materialData_; }
	D3D12_GPU_VIRTUAL_ADDRESS GetMaterialGPUAddress() const {
		return materialResource_->GetGPUVirtualAddress();
	}

private:
	void CreateVertexData();
	void CreateMaterial();
	static MaterialData LoadMaterialTemplateFile(
		const std::string& directoryPath, const std::string& filename);
	static ModelData LoadObjFile(
		const std::string& directoryPath, const std::string& filename);

	ModelCommon* modelCommon_ = nullptr;
	ModelData modelData_;
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	VertexData* vertexData_ = nullptr;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;
};
