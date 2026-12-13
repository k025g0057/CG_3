#include "TextureManager.h"
#include "DirectXManager.h"
#include "StringUtility.h"
#include <algorithm>
#include <cassert>
#include <d3dx12.h>
#include <iterator>

TextureManager* TextureManager::instance_ = nullptr;
uint32_t TextureManager::kSRVIndexTop = 1;

void TextureManager::Initialize(DirectXManager* directXManager) {
	assert(directXManager != nullptr);
	directXManager_ = directXManager;
	// 最大SRV数に合わせて、テクスチャデータ配列の容量をあらかじめ確保する。
	// 最終番号はEngineのinstancing用に空ける。
	textureDatas_.reserve(DirectXManager::kMaxSRVCount - kSRVIndexTop - 1);
}

void TextureManager::LoadTexture(const std::string& filePath) {
	// 同じパスのテクスチャが読み込み済みなら、重複して読み込まない。
	auto it = std::find_if(
		textureDatas_.begin(),
		textureDatas_.end(),
		[&filePath](const TextureData& textureData) {
			return textureData.filePath == filePath;
		}
	);
	if (it != textureDatas_.end()) {
		return;
	}

	// SRVの範囲を超えず、最終番号のinstancing用領域にも重ならないようにする。
	assert(textureDatas_.size() + kSRVIndexTop < DirectXManager::kMaxSRVCount - 1);
	textureDatas_.resize(textureDatas_.size() + 1);
	TextureData& textureData = textureDatas_.back();
	textureData.filePath = filePath;

	// ファイルを読み込み、ミップマップを作成する。
	const std::wstring filePathW = StringUtility::ConvertString(filePath);
	DirectX::ScratchImage image;
	HRESULT hr = DirectX::LoadFromWICFile(filePathW.c_str(), DirectX::WIC_FLAGS_NONE, nullptr, image);
	assert(SUCCEEDED(hr));

	DirectX::ScratchImage mipImages;
	hr = DirectX::GenerateMipMaps(
		image.GetImages(),
		image.GetImageCount(),
		image.GetMetadata(),
		DirectX::TEX_FILTER_DEFAULT,
		4,
		mipImages
	);
	assert(SUCCEEDED(hr));
	textureData.metadata = mipImages.GetMetadata();

	// テクスチャリソースを作り、画像データをGPUへ転送する。
	textureData.resource = directXManager_->CreateTextureResource(textureData.metadata);
	std::vector<D3D12_SUBRESOURCE_DATA> subresources;
	DirectX::PrepareUpload(
		directXManager_->GetDevice(),
		mipImages.GetImages(),
		mipImages.GetImageCount(),
		mipImages.GetMetadata(),
		subresources
	);
	const uint64_t intermediateSize = GetRequiredIntermediateSize(
		textureData.resource.Get(), 0, static_cast<UINT>(subresources.size()));
	Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource =
		directXManager_->CreateBufferResource(intermediateSize);

	ID3D12GraphicsCommandList* commandList = directXManager_->GetCommandList();
	UpdateSubresources(
		commandList,
		textureData.resource.Get(),
		intermediateResource.Get(),
		0, 0,
		static_cast<UINT>(subresources.size()),
		subresources.data()
	);

	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = textureData.resource.Get();
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_GENERIC_READ;
	commandList->ResourceBarrier(1, &barrier);

	hr = commandList->Close();
	assert(SUCCEEDED(hr));
	ID3D12CommandList* commandLists[] = { commandList };
	directXManager_->GetCommandQueue()->ExecuteCommandLists(1, commandLists);
	uint64_t& fenceValue = directXManager_->GetFenceValue();
	++fenceValue;
	hr = directXManager_->GetCommandQueue()->Signal(directXManager_->GetFence().Get(), fenceValue);
	assert(SUCCEEDED(hr));
	if (directXManager_->GetFence()->GetCompletedValue() < fenceValue) {
		hr = directXManager_->GetFence()->SetEventOnCompletion(fenceValue, directXManager_->GetFenceEvent());
		assert(SUCCEEDED(hr));
		WaitForSingleObject(directXManager_->GetFenceEvent(), INFINITE);
	}
	hr = directXManager_->GetCommandAllocator()->Reset();
	assert(SUCCEEDED(hr));
	hr = commandList->Reset(directXManager_->GetCommandAllocator().Get(), nullptr);
	assert(SUCCEEDED(hr));

	// TextureDataの番号に対応するSRVを作成する。
	const uint32_t srvIndex = static_cast<uint32_t>(textureDatas_.size() - 1) + kSRVIndexTop;
	textureData.srvHandleCPU = directXManager_->GetSRVCPUDescriptorHandle(srvIndex);
	textureData.srvHandleGPU = directXManager_->GetSRVGPUDescriptorHandle(srvIndex);
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = textureData.metadata.format;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = static_cast<UINT>(textureData.metadata.mipLevels);
	directXManager_->GetDevice()->CreateShaderResourceView(
		textureData.resource.Get(), &srvDesc, textureData.srvHandleCPU);
}

D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetSrvHandleGPU(uint32_t textureIndex) const {
	assert(textureIndex < textureDatas_.size());
	return textureDatas_[textureIndex].srvHandleGPU;
}

const DirectX::TexMetadata& TextureManager::GetTextureMetadata(uint32_t textureIndex) const {
	assert(textureIndex < textureDatas_.size());
	return textureDatas_[textureIndex].metadata;
}

uint32_t TextureManager::GetTextureIndexByFilePath(const std::string& filePath) const {
	auto it = std::find_if(
		textureDatas_.begin(),
		textureDatas_.end(),
		[&filePath](const TextureData& textureData) {
			return textureData.filePath == filePath;
		}
	);
	assert(it != textureDatas_.end());
	return static_cast<uint32_t>(std::distance(textureDatas_.begin(), it));
}

TextureManager* TextureManager::GetInstance() {
	if (instance_ == nullptr) {
		instance_ = new TextureManager();
	}
	return instance_;
}

void TextureManager::Finalize() {
	delete instance_;
	instance_ = nullptr;
}
