#include "Render/Inc/ShadowPass.h"

ShadowPass::ShadowPass(ID3D11Device* device)
    : m_directional(device, 2048, ShadowRenderTarget::Type::Directional),
      m_point(device, 512, ShadowRenderTarget::Type::Cube) {
    D3D11_RASTERIZER_DESC rasterizer{};
    rasterizer.FillMode = D3D11_FILL_SOLID;
    rasterizer.CullMode = D3D11_CULL_NONE;
    rasterizer.DepthClipEnable = TRUE;
    rasterizer.DepthBias = 32;
    rasterizer.SlopeScaledDepthBias = 1.5f;
    rasterizer.DepthBiasClamp = 0.001f;
    ThrowIfFailed(device->CreateRasterizerState(&rasterizer, m_rasterizer.GetAddressOf()),
                  "CreateRasterizerState (shadows)");

    D3D11_SAMPLER_DESC sampler{};
    sampler.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
    sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
    sampler.BorderColor[0] = 1.0f;
    sampler.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
    sampler.MaxAnisotropy = 1;
    ThrowIfFailed(device->CreateSamplerState(&sampler, m_sampler.GetAddressOf()),
                  "CreateSamplerState (shadows)");
}

void ShadowPass::Render(ID3D11DeviceContext* context, const DirectionLight& sun,
                        const PointLight& point, std::span<Mesh* const> casters) {
    ID3D11ShaderResourceView* empty[2]{};
    context->PSSetShaderResources(ShadowSlot, 2, empty);
    context->RSSetState(m_rasterizer.Get());
    context->OMSetDepthStencilState(nullptr, 0);
    context->OMSetBlendState(nullptr, nullptr, 0xffffffff);

    const auto draw = [&](const XMFLOAT4X4& lightMatrix) {
        for (auto* mesh : casters) {
            mesh->RenderShadow(lightMatrix);
        }
    };

    m_directional.BindAndClear(context);
    draw(sun.GetViewProjectionMatrix());

    const auto faces = point.GetShadowMatrices();
    for (UINT face = 0; face < faces.size(); ++face) {
        m_point.BindAndClear(context, face);
        draw(faces[face]);
    }
    context->OMSetRenderTargets(0, nullptr, nullptr);
}

void ShadowPass::BindForLighting(ID3D11DeviceContext* context) const {
    ID3D11ShaderResourceView* maps[] = {m_directional.GetShadowMap(), m_point.GetShadowMap()};
    context->PSSetShaderResources(ShadowSlot, 2, maps);
    context->PSSetSamplers(ShadowSlot, 1, m_sampler.GetAddressOf());
}
