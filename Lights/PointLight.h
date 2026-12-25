//
// Created by kotk4 on 21.09.2024.
//

#ifndef RENDER_POINTLIGHT_H
#define RENDER_POINTLIGHT_H

#include "DirectXMath.h"
#include <array>
#include "Render/Inc/ConstantBufferTypes.h"
using namespace DirectX;

class PointLight{
private:
    PointLightShaderData lightShaderData{};
    XMFLOAT4X4 m_shadowProjection{};
public:
    PointLight();

    void SetAttenuationCoefficients(float linear, float exponent);
    void SetPosition(XMFLOAT3 pos);
    void SetColor(XMFLOAT3 diff, XMFLOAT3 ambient, XMFLOAT3 specular);

    PointLightShaderData GetLightShaderData();
    const XMFLOAT4X4& GetShadowProjection() const { return m_shadowProjection; }
    std::array<XMFLOAT4X4, 6> GetShadowMatrices() const;
};

#endif //RENDER_POINTLIGHT_H
