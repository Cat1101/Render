#pragma once
#include "TesselationShaderProgram.h"
#include "ConstantBufferTypes.h"

struct ShaderTechnique {
    ShaderProgram& forward;
    ShaderProgram& depth;
    ShaderTechnique(ID3D11Device* device, ID3D11DeviceContext* context,
                    ShaderProgram& forward, ShaderProgram& depth);
};

struct Material {
    const ShaderTechnique& technique;
    Texture& color;
    Texture& normal;
    Texture* displacement = nullptr;
    Texture* terrainNormal = nullptr;
    XMFLOAT4 tint{1, 1, 1, 1};

    void Bind(ID3D11DeviceContext* context, bool shadow) const;
};
