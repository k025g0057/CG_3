#include "Object3d.h"
#include "object3dCommon.h"
#include "Model.h"
#include "ModelManager.h"
#include "../base/DirectXManager.h"

void Object3d::SetModel(const std::string& filePath) {
	model_ = ModelManager::GetInstance()->FindModel(filePath);
}

void Object3d::Initialize(Object3dCommon* object3dCommon) {
	object3dCommon_ = object3dCommon;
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
	CreateTransformationMatrix();
	CreateDirectionalLight();
}

void Object3d::Update(const Matrix4x4& projectionMatrix) {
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
	commandList->SetGraphicsRootConstantBufferView(
		1, transformationMatrixResource_->GetGPUVirtualAddress());
	commandList->SetGraphicsRootConstantBufferView(
		3, directionalLightResource_->GetGPUVirtualAddress());
	if (model_) {
		model_->Draw();
	}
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
