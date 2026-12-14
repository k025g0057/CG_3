#pragma once

#include <d3d12.h>
#include <wrl.h>

class DirectXManager;

// すべての3Dオブジェクトで共有する機能。
class Object3dCommon {
public:
	void Initialize(DirectXManager* directXManager);
	DirectXManager* GetDirectXManager() const { return directXManager_; }
	void CommonDrawSetting();

private:
	void CreateRootSignature();
	void CreateGraphicsPipelineState();

	DirectXManager* directXManager_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_;
};
