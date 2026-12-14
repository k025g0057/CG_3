#include "object3dCommon.h"
#include "../base/DirectXManager.h"

void Object3dCommon::Initialize(DirectXManager* directXManager) {
    directXManager_ = directXManager;
    // 共有描画機能は後続のスライドで実装する。
}

void Object3dCommon::CommonDrawSetting() {
    ID3D12GraphicsCommandList* commandList =
        directXManager_->GetCommandList();

    // Root Signatureを設定
    commandList->SetGraphicsRootSignature(rootSignature_.Get());

    // Graphics Pipeline Stateを設定
    commandList->SetPipelineState(graphicsPipelineState_.Get());

    // 頂点を三角形リストとして描画
    commandList->IASetPrimitiveTopology(
        D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}