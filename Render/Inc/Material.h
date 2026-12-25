#pragma once
#include "TesselationShaderProgram.h"
#include "ConstantBufferTypes.h"

enum class RenderPassType { Forward, Shadow, DepthOnly };

struct ShaderTechnique {
    ShaderProgram& forward;
    ShaderProgram& depth;
    ShaderTechnique(ID3D11Device* device, ID3D11DeviceContext* context,
                    ShaderProgram& forward, ShaderProgram& depth);
};

struct Material {
    const ShaderTechnique& technique;
    Texture* baseColor = nullptr;
    Texture* normal = nullptr;
    Texture* displacement = nullptr;
    Texture* terrainNormal = nullptr;
    Texture* orm = nullptr;
    Texture* emissive = nullptr;
    Texture* metallic = nullptr;
    Texture* roughness = nullptr;
    Texture* ao = nullptr;
    Texture* opacity = nullptr;
    MaterialProperties properties;

    bool Transparent() const { return opacity || properties.opacity < 1; }
    MaterialCB Bind(ID3D11DeviceContext* context, RenderPassType pass) const;
};
