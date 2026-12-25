//
// Created by kotk4 on 21.09.2024.
//
#include "PointLight.h"

PointLight::PointLight() {
    XMStoreFloat4x4(&m_shadowProjection, XMMatrixPerspectiveFovLH(XM_PIDIV2, 1.0f, 0.05f, 16.0f));
    lightShaderData.pos = XMFLOAT3(0.0f, 0.0f, 0.0f);

    lightShaderData.diffuse = XMFLOAT3(1.0f, 1.0f, 1.0f);
    lightShaderData.ambient = XMFLOAT3(0.1f, 0.1f, 0.1f);
    lightShaderData.specular = XMFLOAT3(0.0f, 0.0f, 0.0f);

    lightShaderData.attenuationLinC = 1.0f;
    lightShaderData.attenuationExpC = 1.0f;
}

void PointLight::SetAttenuationCoefficients(float linear, float exponent) {
    lightShaderData.attenuationLinC = linear;
    lightShaderData.attenuationExpC = exponent;
}

void PointLight::SetPosition(XMFLOAT3 pos) {
    lightShaderData.pos = pos;
}

void PointLight::SetColor(XMFLOAT3 diff, XMFLOAT3 ambient, XMFLOAT3 specular) {
    lightShaderData.diffuse = diff;
    lightShaderData.ambient = ambient;
    lightShaderData.specular = specular;
}

PointLightShaderData PointLight::GetLightShaderData() {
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
