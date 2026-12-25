//
// Created by kotk4 on 31.08.2024.
//

#ifndef RENDER_CONSTANTBUFFERTYPES_H
#define RENDER_CONSTANTBUFFERTYPES_H

#include <cstddef>
#include "DirectXMath.h"

using namespace DirectX;

struct DirectionLightShaderData {
    XMFLOAT3 dir{};
    float intensity = 1;
    XMFLOAT3 color{1, 1, 1};
    float pad{};
};

struct PointLightShaderData {
    XMFLOAT3 pos{};
    float range = 16;
    XMFLOAT3 color{1, 1, 1};
    float intensity = 1;
};

struct SpotLightShaderData {
    XMFLOAT3 pos{};
    float range = 16;
    XMFLOAT3 color{1, 1, 1};
    float intensity = 1;
    XMFLOAT3 dir{0, 0, 1};
    float innerCos = 0.96f;
    float outerCos = 0.9f;
    float pad[3]{};
};

struct FrameCB {
    DirectionLightShaderData dirLight{};
    XMFLOAT2 pointDepth{};
    unsigned pointLightCount{};
    unsigned shadows{};
    XMFLOAT4X4 lightMatrix{};
    float time{}, deltaTime{};
    unsigned spotLightCount{};
    float iblStrength{};
};

static_assert(sizeof(PointLightShaderData) == 32 && sizeof(SpotLightShaderData) == 64);

struct TileCB {
    XMFLOAT4X4 view, inverseProjection;
    unsigned width, height, columns, samples;
    unsigned capacity, tileSize, enabled, pad;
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

struct MaterialProperties {
    XMFLOAT3 baseColor{1, 1, 1};
    float opacity = 1;
    XMFLOAT3 emissive{};
    float emissiveStrength = 1;
    float metallic = 0;
    float roughness = 0.5f;
    float ao = 1;
    float normalStrength = 1;
};

struct MaterialCB {
    MaterialProperties properties;
    unsigned maps;
    float pad[3]{};
};
struct PassCB { float exposure; unsigned toneMap, showDepth, pad; };

static_assert(offsetof(FrameCB, lightMatrix) == 48 && sizeof(FrameCB) == 128);
static_assert(sizeof(ViewCB) == 96 && sizeof(ObjectCB) == 80);
static_assert(offsetof(MaterialCB, maps) == 48 && sizeof(MaterialCB) == 64 && sizeof(PassCB) == 16);
#endif
