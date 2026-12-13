#pragma once

#include <d3d12.h>
#include <string>
#include <vector>
#include <wrl.h>
#include "DirectXTex.h"

class DirectXManager;

// テクスチャマネージャー
class TextureManager {
public:
	void Initialize(DirectXManager* directXManager);
	void LoadTexture(const std::string& filePath);
	uint32_t GetTextureIndexByFilePath(const std::string& filePath) const;
	const DirectX::TexMetadata& GetTextureMetadata(uint32_t textureIndex) const;
	D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(uint32_t textureIndex) const;

	// シングルトンインスタンスを取得する
	static TextureManager* GetInstance();
	// シングルトンインスタンスを解放する
	void Finalize();

private:
	// テクスチャ1枚分のデータ
	struct TextureData {
		std::string filePath;
		DirectX::TexMetadata metadata{};
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU{};
		D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU{};
	};

	static TextureManager* instance_;
	// SRV 0はImGuiが使うため、テクスチャの開始番号は1。
	static uint32_t kSRVIndexTop;
	DirectXManager* directXManager_ = nullptr;
	std::vector<TextureData> textureDatas_;

	TextureManager() = default;
	~TextureManager() = default;
	TextureManager(const TextureManager&) = delete;
	TextureManager& operator=(const TextureManager&) = delete;
};
