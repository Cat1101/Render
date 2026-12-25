#include "DirectionLight.h"
#include <stdexcept>
#include <cmath>
//
// Created by kotk4 on 13.09.2024.
//
DirectionLight::DirectionLight() {
    SetDirection({0.0f, -1.0f, 0.0f});

    lightShaderData.diffuse = XMFLOAT3(1.0f, 1.0f, 1.0f);
    lightShaderData.ambient = XMFLOAT3(0.1f, 0.1f, 0.1f);
    lightShaderData.specular = XMFLOAT3(0.0f, 0.0f, 0.0f);

    GenerateProjectionMatrix();
}

DirectionLightShaderData DirectionLight::GetLightShaderData() {
    return lightShaderData;
}

void DirectionLight::SetDirection(XMFLOAT3 dir) {
    const auto direction = XMLoadFloat3(&dir);
    if (XMVectorGetX(XMVector3LengthSq(direction)) < 1e-10f) {
        throw std::invalid_argument("Directional light direction must be nonzero");
    }
    XMStoreFloat3(&lightShaderData.dir, XMVector3Normalize(direction));

    GenerateViewMatrix();
}

void DirectionLight::SetColor(XMFLOAT3 diff, XMFLOAT3 ambient, XMFLOAT3 specular) {
    lightShaderData.diffuse = diff;
    lightShaderData.ambient = ambient;
    lightShaderData.specular = specular;
}

void DirectionLight::GenerateViewMatrix() {
    const auto direction = XMLoadFloat3(&lightShaderData.dir);
    const auto up = std::abs(lightShaderData.dir.y) > 0.99f
        ? XMVectorSet(0, 0, 1, 0) : XMVectorSet(0, 1, 0, 0);
    const auto eye = XMVectorScale(direction, -12.0f);
    XMStoreFloat4x4(&m_viewMatrix, XMMatrixLookToLH(eye, direction, up));
}

void DirectionLight::GenerateProjectionMatrix() {
    // The rotating terrain fits inside a radius of 9 around the origin.
    XMStoreFloat4x4(&m_projectionMatrix, XMMatrixOrthographicLH(18.0f, 18.0f, 0.1f, 24.0f));
}

XMFLOAT4X4 DirectionLight::GetViewProjectionMatrix() const {
    XMFLOAT4X4 result;
    XMStoreFloat4x4(&result, XMLoadFloat4x4(&m_viewMatrix) * XMLoadFloat4x4(&m_projectionMatrix));
    return result;
}

XMFLOAT4X4 DirectionLight::GetViewMatrix() {
    return m_viewMatrix;
}

XMFLOAT4X4 DirectionLight::GetProjectionMatrix() {
    return m_projectionMatrix;
}
