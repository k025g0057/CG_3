#pragma once

#include <cstdint>
#include <d3d12.h>
#include <string>
#include <wrl.h>
#include "../base/MathTypes.h"

class SpriteCommon;

// スプライト
class Sprite {
    // 頂点データ
    struct VertexData {
        Vector4 position;
        Vector2 texcoord;
        Vector3 normal;
    };

    // マテリアルデータ
    struct Material {
        Vector4 color;
        int32_t enableLighting;
        float padding[3];
        Matrix4x4 uvTransform;
    };

    // 座標変換行列データ
    struct TransformationMatrix {
        Matrix4x4 WVP;
        Matrix4x4 World;
    };

public:
	// 初期化
	void Initialize(
		SpriteCommon* spriteCommon,
		uint32_t textureIndex = 0xFFFFFFFFu);
	void ChangeTexture(const std::string& textureFilePath);
	// Spriteの頂点データと座標変換行列を更新する
	void Update();
	// Spriteを描画する
	void Draw(D3D12_GPU_VIRTUAL_ADDRESS directionalLightAddress);

	// 既存UIからSpriteのマテリアルを操作する
	const Vector4& GetColor() const { return materialData_->color; }
	void SetColor(const Vector4& color) { materialData_->color = color; }
	void SetUVTransform(const Matrix4x4& uvTransform) { materialData_->uvTransform = uvTransform; }

	// Spriteの座標を取得・設定する
	const Vector2& GetPosition() const { return position_; }
	void SetPosition(const Vector2& position) { position_ = position; }
	// SpriteのZ軸回転（ラジアン）を取得・設定する
	float GetRotation() const { return rotation_; }
	void SetRotation(float rotation) { rotation_ = rotation; }
	// Spriteのサイズを取得・設定する
	const Vector2& GetSize() const { return size_; }
	void SetSize(const Vector2& size) { size_ = size; }
	// アンカーポイントを取得・設定する（左上が0,0、右下が1,1）
	const Vector2& GetAnchorPoint() const { return anchorPoint_; }
	void SetAnchorPoint(const Vector2& anchorPoint) { anchorPoint_ = anchorPoint; }
	// 左右・上下反転を取得・設定する
	bool GetIsFlipX() const { return isFlipX_; }
	void SetIsFlipX(bool isFlipX) { isFlipX_ = isFlipX; }
	bool GetIsFlipY() const { return isFlipY_; }
	void SetIsFlipY(bool isFlipY) { isFlipY_ = isFlipY; }
	// テクスチャ切り出し範囲をピクセル単位で取得・設定する
	const Vector2& GetTextureLeftTop() const { return textureLeftTop_; }
	void SetTextureLeftTop(const Vector2& leftTop) { textureLeftTop_ = leftTop; }
	const Vector2& GetTextureSize() const { return textureSize_; }
	void SetTextureSize(const Vector2& size) { textureSize_ = size; }

private:
	// Spriteの頂点・インデックスデータを作成する
	void CreateVertexData();
	// Spriteのマテリアルを作成する
	void CreateMaterial();
	// Spriteの座標変換行列を作成する
	void CreateTransformationMatrix();
	// テクスチャ情報から範囲とSpriteサイズを設定する
	void AdjustTextureSize();

	SpriteCommon* spriteCommon_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

	VertexData* vertexData_ = nullptr;
	uint32_t* indexData_ = nullptr;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
	TransformationMatrix* transformationMatrixData_ = nullptr;

	Transform transform_{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
	Vector2 position_{ 0.0f, 0.0f };
	float rotation_ = 0.0f;
	Vector2 size_{ 640.0f, 360.0f };
	Vector2 anchorPoint_{ 0.0f, 0.0f };
	bool isFlipX_ = false;
	bool isFlipY_ = false;
	Vector2 textureLeftTop_{ 0.0f, 0.0f };
	Vector2 textureSize_{ 100.0f, 100.0f };
	uint32_t textureIndex_ = 0;
};
