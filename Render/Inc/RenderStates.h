#pragma once
#include "DxUtils.h"
#include <d3d11.h>

enum class Pipeline { Shadow, DepthOnly, Opaque, OpaqueEqual, Sky, Transparent, Screen };

class RenderStates {
public:
    explicit RenderStates(ID3D11Device* device);
    void Apply(ID3D11DeviceContext* context, Pipeline pass) const;
private:
    ComPtr<ID3D11RasterizerState> shadow, solid, twoSided;
    ComPtr<ID3D11DepthStencilState> readOnly, equal, disabled;
    ComPtr<ID3D11BlendState> alpha;
    ComPtr<ID3D11SamplerState> comparison, linear, material;
};
