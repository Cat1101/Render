//
// Created by kotk4 on 21.09.2024.
//
#include "PointLight.h"

#include <stdexcept>

PointLight::PointLight() {
    SetRange(lightShaderData.range);
}

void PointLight::SetRange(float range) {
    if (!(range > 0.05f)) throw std::invalid_argument("Point range must exceed shadow near plane");
    lightShaderData.range = range;
    XMStoreFloat4x4(&m_shadowProjection, XMMatrixPerspectiveFovLH(XM_PIDIV2, 1, 0.05f, range));
}

void PointLight::SetPosition(XMFLOAT3 pos) {
    lightShaderData.pos = pos;
}

void PointLight::SetColor(XMFLOAT3 color, float intensity) {
    lightShaderData.color = color;
    lightShaderData.intensity = intensity;
}

PointLightShaderData PointLight::GetLightShaderData() const {
    return lightShaderData;
}


std::array<XMFLOAT4X4, 6> PointLight::GetShadowMatrices() const {
    // TextureCube face order: +X, -X, +Y, -Y, +Z, -Z.
    static constexpr XMFLOAT3 directions[] = {
        {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}
    };
    static constexpr XMFLOAT3 up[] = {
        {0, 1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}, {0, 1, 0}, {0, 1, 0}
    };

    const auto eye = XMLoadFloat3(&lightShaderData.pos);
    const auto projection = XMLoadFloat4x4(&m_shadowProjection);
    std::array<XMFLOAT4X4, 6> matrices;
    for (size_t i = 0; i < matrices.size(); ++i) {
        const auto view = XMMatrixLookToLH(eye, XMLoadFloat3(&directions[i]), XMLoadFloat3(&up[i]));
        XMStoreFloat4x4(&matrices[i], view * projection);
    }
    return matrices;
}
