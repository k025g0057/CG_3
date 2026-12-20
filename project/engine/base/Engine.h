#pragma once

#include <Windows.h>
#include <cstdint>
#include <string>
#include <fstream>   
#include <d3d12.h>
#include <dxgi1_6.h>
#include <dxcapi.h>
#include "DirectXTex.h"
#include <vector>
#include <wrl.h>
#include "Sound.h"
#include "WinApp.h"
#include "DirectXManager.h"
#include "MathTypes.h"
#include "DebugCamera.h"

using Microsoft::WRL::ComPtr;

class Input;
class Sprite;
class SpriteCommon;
class Object3d;
class Object3dCommon;
class Model;
class ModelCommon;

struct TransformationMatrix {
    Matrix4x4 wvp;
    Matrix4x4 World;
};

struct Particle {
    Transform transform;
    Vector3 velocity;
};

struct VertexData {
    Vector4 position;
    Vector2 texcoord;
    Vector3 normal;
};

class Engine {
public:
    Engine() = default;
    ~Engine() = default;

    // エンジンの初期化
    void Initialize(HINSTANCE hInstance, int nCmdShow, DirectXManager* directXManager, SpriteCommon* spriteCommon);
    
    // メインループの実行
    void Run();
    
    // エンジンの終了処理
    void Finalize();

    // ウィンドウプロシージャ
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

    DebugCamera* GetDebugCamera() { return &debugCamera_; } 

private:
    // 内部初期化ステップ
    void InitializeLog();
    void InitializePipeline();
    void InitializeResources();

    // ループ処理内部
    void Update();
    void Draw();

private:
    // ウィンドウ関連
    WinApp winApp_;
    DirectXManager* directXManager_ = nullptr;

    // ログ関連
    std::ofstream logStream_;

    // Pipeline 関連
    ComPtr<ID3D12RootSignature> rootSignature_;
    ComPtr<ID3D12RootSignature> particleRootSignature_;
    ComPtr<ID3D12PipelineState> graphicsPipelineState_;

    // 描画リソース・状態
    ComPtr<ID3D12Resource> vertexResourceSphere_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferViewSphere_{};
    uint32_t kNumSphereVertices_ = 0;

    ComPtr<ID3D12Resource> instancingResource_;
    TransformationMatrix* instancingData_ = nullptr;

    static constexpr uint32_t kNumInstance = 10;
    Particle particles[kNumInstance]{};

    D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU_{};

    D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU_{};

    D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU2_{};

    // ゲーム状態・UI制御用変数
    Transform uvTransformSprite_{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    Matrix4x4 projectionMatrix_{};

    bool drawSphere_ = false;
    bool updateParticles_ = false;
    bool useMonsterBall_ = true;

    Sound sound;
    SoundData soundData1;

    Input* input = nullptr;
    std::vector<Sprite*> sprites_;
    SpriteCommon* spriteCommon_ = nullptr;
    Object3dCommon* object3dCommon_ = nullptr;
    Object3d* object3d_ = nullptr;
    Object3d* object3d2_ = nullptr;
    ModelCommon* modelCommon_ = nullptr;
    Model* model_ = nullptr;

    DebugCamera debugCamera_;

    ComPtr<ID3D12PipelineState> particlePipelineState_;
};
