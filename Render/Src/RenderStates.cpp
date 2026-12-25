#include "Render/Inc/RenderStates.h"

RenderStates::RenderStates(ID3D11Device* device) {
    D3D11_RASTERIZER_DESC rasterizer{};
    rasterizer.FillMode = D3D11_FILL_SOLID;
    rasterizer.CullMode = D3D11_CULL_NONE;
    rasterizer.DepthClipEnable = TRUE;
    rasterizer.DepthBias = 32;
    rasterizer.SlopeScaledDepthBias = 1.5f;
    rasterizer.DepthBiasClamp = 0.001f;
    ThrowIfFailed(device->CreateRasterizerState(&rasterizer, shadow.GetAddressOf()),
                  "CreateRasterizerState (shadows)");

    D3D11_SAMPLER_DESC sampler{};
    sampler.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
    sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
    sampler.BorderColor[0] = 1.0f;
    sampler.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
    sampler.MaxAnisotropy = 1;
    ThrowIfFailed(device->CreateSamplerState(&sampler, comparison.GetAddressOf()),
                  "CreateSamplerState (shadows)");
    rasterizer.DepthBias = 0;
    rasterizer.DepthBiasClamp = rasterizer.SlopeScaledDepthBias = 0;
    rasterizer.MultisampleEnable = TRUE;
    ThrowIfFailed(device->CreateRasterizerState(&rasterizer, twoSided.GetAddressOf()), "Two sided");
    // OBJ import mirrors Z without reversing indices.
    rasterizer.CullMode = D3D11_CULL_FRONT;
    ThrowIfFailed(device->CreateRasterizerState(&rasterizer, solid.GetAddressOf()), "Solid");

    D3D11_DEPTH_STENCIL_DESC depth{};
    depth.DepthEnable = TRUE;
    depth.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    ThrowIfFailed(device->CreateDepthStencilState(&depth, readOnly.GetAddressOf()), "Read only");
    depth.DepthFunc = D3D11_COMPARISON_EQUAL;
    ThrowIfFailed(device->CreateDepthStencilState(&depth, equal.GetAddressOf()), "Prepass depth test");
    depth.DepthEnable = FALSE;
    ThrowIfFailed(device->CreateDepthStencilState(&depth, disabled.GetAddressOf()), "Screen depth");

    D3D11_BLEND_DESC blend{};
    auto& target = blend.RenderTarget[0];
    target.BlendEnable = TRUE;
    target.SrcBlend = D3D11_BLEND_SRC_ALPHA;
    target.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    target.SrcBlendAlpha = D3D11_BLEND_ONE;
    target.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    target.BlendOp = target.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    target.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ThrowIfFailed(device->CreateBlendState(&blend, alpha.GetAddressOf()), "Transparency");
    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    ThrowIfFailed(device->CreateSamplerState(&sampler, linear.GetAddressOf()), "Screen sampler");

    sampler.Filter = D3D11_FILTER_ANISOTROPIC;
    sampler.AddressU = sampler.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    sampler.MaxLOD = D3D11_FLOAT32_MAX;
    sampler.MaxAnisotropy = 16;
    ThrowIfFailed(device->CreateSamplerState(&sampler, material.GetAddressOf()), "Material sampler");
}

void RenderStates::Apply(ID3D11DeviceContext* context, Pipeline pass) const {
    const bool screen = pass == Pipeline::Screen;
    const bool sky = pass == Pipeline::Sky;
    const bool transparent = pass == Pipeline::Transparent;
    context->RSSetState(pass == Pipeline::Shadow ? shadow.Get() :
                        (sky || screen ? twoSided.Get() : solid.Get()));
    // Default D3D11 depth state is LESS with writes enabled.
    ID3D11DepthStencilState* depth = nullptr;
    if (screen) depth = disabled.Get();
    else if (sky || transparent) depth = readOnly.Get();
    else if (pass == Pipeline::OpaqueEqual) depth = equal.Get();
    context->OMSetDepthStencilState(depth, 0);
    context->OMSetBlendState(transparent ? alpha.Get() : nullptr, nullptr, 0xffffffff);
    context->PSSetSamplers(7, 1, comparison.GetAddressOf());
    if (pass == Pipeline::Opaque || pass == Pipeline::OpaqueEqual || transparent) {
        context->PSSetSamplers(0, 1, material.GetAddressOf());
    }
    if (screen) {
        context->PSSetSamplers(0, 1, linear.GetAddressOf());
    }
}
