//
// Created by kotk4 on 31.08.2024.
//

#ifndef RENDER_CONSTANTBUFFERTYPES_H
#define RENDER_CONSTANTBUFFERTYPES_H

#include <cstddef>
#include "DirectXMath.h"

using namespace DirectX;

struct DirectionLightShaderData{
    XMFLOAT3 dir;
    float pad1;
    XMFLOAT3 ambient;
    float pad2;
    XMFLOAT3 diffuse;
    float pad3;
    XMFLOAT3 specular;
    float pad4;
};

struct PointLightShaderData{
    XMFLOAT3 pos;

    float attenuationLinC;
    float attenuationExpC;

    XMFLOAT3 ambient;
    XMFLOAT3 diffuse;
    float pad1;
    XMFLOAT3 specular;
    float pad2;
};

struct SpotLightShaderData{
    XMFLOAT3 pos;
    float pad1;
    XMFLOAT3 dir;

    float innerConeAngle;
    float outerConeAngle;

    XMFLOAT3 ambient;
    XMFLOAT3 diffuse;
    float pad2;
    XMFLOAT3 specular;
    float pad3;
};

struct DefaultLitVertexCB{
    DefaultLitVertexCB(){
        XMStoreFloat4x4(&cameraMatrix, XMMatrixIdentity());
        XMStoreFloat4x4(&modelTransform, XMMatrixIdentity());
    }

    XMFLOAT4X4 cameraMatrix{};
    XMFLOAT4X4 modelTransform{};
    XMFLOAT4X4 lightMatrix{};
    XMFLOAT3 viewDir{};
    float pad{};
};

static_assert(sizeof(DefaultLitVertexCB) == 208);
static_assert(offsetof(DefaultLitVertexCB, lightMatrix) == 128);
static_assert(offsetof(DefaultLitVertexCB, viewDir) == 192);

struct DefaultLightingCB{
    static constexpr std::size_t MaxPointLights = 4;

    DirectionLightShaderData dirLight{};
    PointLightShaderData pointLights[MaxPointLights]{};
    SpotLightShaderData spotLights[4]{};
    XMFLOAT2 pointDepth{};
    unsigned int pointLightCount{};
    float padding{};
};

struct ShadowRenderCB{
    XMFLOAT4X4 lightWVP{};
    XMFLOAT4X4 model{};
};

static_assert(sizeof(ShadowRenderCB) == 128);
static_assert(offsetof(DefaultLightingCB, pointDepth) == 640);
static_assert(sizeof(DefaultLightingCB) == 656);

#endif //RENDER_CONSTANTBUFFERTYPES_H
