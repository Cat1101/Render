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

struct FrameCB {
    DirectionLightShaderData dirLight{};
    PointLightShaderData pointLights[4]{};
    SpotLightShaderData spotLights[4]{};
    XMFLOAT2 pointDepth{};
    unsigned pointLightCount{};
    unsigned shadows{};
    XMFLOAT4X4 lightMatrix{};
    float time{}, deltaTime{}, pad[2]{};
};

struct ViewCB {
    XMFLOAT4X4 cameraMatrix;
    XMFLOAT3 viewDir{};
    float pad{};
    XMFLOAT3 cameraPosition{};
    float pad2{};
};

struct ObjectCB {
    XMFLOAT4X4 modelMatrix;
    unsigned receivesShadow;
    float pad[3]{};
};

struct MaterialCB { XMFLOAT4 tint; };
struct PassCB { float exposure; unsigned toneMap, showDepth, pad; };

static_assert(offsetof(FrameCB, lightMatrix) == 656 && sizeof(FrameCB) == 736);
static_assert(sizeof(ViewCB) == 96 && sizeof(ObjectCB) == 80);
static_assert(sizeof(MaterialCB) == 16 && sizeof(PassCB) == 16);
#endif
