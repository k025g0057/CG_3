#pragma once

#include <d3d12.h>
#include <string>
#include <wrl.h>
#include "../base/MathTypes.h"

class Object3dCommon;
class Model;

// 位置や回転を持つ3Dオブジェクト。
class Object3d {
public:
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
	void SetModel(Model* model) { model_ = model; }
	void SetModel(const std::string& filePath);
	void SetScale(const Vector3& scale) { transform_.scale = scale; }
	void SetRotate(const Vector3& rotate) { transform_.rotate = rotate; }
	void SetTranslate(const Vector3& translate) { transform_.translate = translate; }
	const Vector3& GetScale() const { return transform_.scale; }
	const Vector3& GetRotate() const { return transform_.rotate; }
	const Vector3& GetTranslate() const { return transform_.translate; }
	TransformationMatrix* GetTransformationMatrixData() { return transformationMatrixData_; }
	D3D12_GPU_VIRTUAL_ADDRESS GetTransformationMatrixGPUAddress() const {
		return transformationMatrixResource_->GetGPUVirtualAddress();
	}
	DirectionalLight* GetDirectionalLightData() { return directionalLightData_; }
	D3D12_GPU_VIRTUAL_ADDRESS GetDirectionalLightGPUAddress() const {
		return directionalLightResource_->GetGPUVirtualAddress();
	}

private:
	void CreateTransformationMatrix();
	void CreateDirectionalLight();

	Object3dCommon* object3dCommon_ = nullptr;
	Model* model_ = nullptr;
	Transform transform_{};
	Transform cameraTransform_{};
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
	TransformationMatrix* transformationMatrixData_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
	DirectionalLight* directionalLightData_ = nullptr;
};
