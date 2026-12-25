#pragma once
#include "ComputeShader.h"
#include "RenderContext.h"

class LightCullingPass {
public:
    explicit LightCullingPass(ID3D11Device* device)
        : single(device, L"LightCulling.hlsl", "CullSingle"),
          multi(device, L"LightCulling.hlsl", "CullMS"), constants(device) {}
    void Execute(RenderContext& context, const ViewData& view, const ViewTarget& target);
    void UseForward(ID3D11DeviceContext* gpu);
private:
    ComputeShader single, multi;
    ConstantBuffer<TileCB> constants;
};
