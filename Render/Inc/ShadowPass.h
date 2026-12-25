#pragma once

#include <span>
#include "ShadowRenderTarget.h"
#include "Mesh.h"
#include "Lights/DirectionLight.h"
#include "Lights/PointLight.h"

class ShadowPass {
public:
    explicit ShadowPass(ID3D11Device* device);

    void Render(ID3D11DeviceContext* context, const DirectionLight& sun,
                const PointLight& point, std::span<Mesh* const> casters);
    void BindForLighting(ID3D11DeviceContext* context) const;

private:
    // Lighting.hlsli reads the directional and point maps at t7/t8, with s7.
    static constexpr UINT ShadowSlot = 7;

    ShadowRenderTarget m_directional;
    ShadowRenderTarget m_point;
    ComPtr<ID3D11SamplerState> m_sampler;
    ComPtr<ID3D11RasterizerState> m_rasterizer;
};
