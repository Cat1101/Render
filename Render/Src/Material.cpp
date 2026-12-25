#include "Render/Inc/Material.h"

ShaderTechnique::ShaderTechnique(ID3D11Device* device, ID3D11DeviceContext* context,
                                 ShaderProgram& forward, ShaderProgram& depth)
    : forward(forward), depth(depth) {
    D3D11_INPUT_ELEMENT_DESC ied[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,
                    0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,
                    0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT,
                    0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TAN", 0, DXGI_FORMAT_R32G32B32_FLOAT,
                    0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"BITAN", 0, DXGI_FORMAT_R32G32B32_FLOAT,
                    0, 44, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };

    forward.SetInputLayout(device, context, ied, std::size(ied));
    depth.SetInputLayout(device, context, ied, std::size(ied));
}

void Material::Bind(ID3D11DeviceContext* context, bool shadow) const {
    auto& shader = shadow ? technique.depth : technique.forward;
    shader.ActivateShader(context);
    if (!shadow) {
        shader.BindTexture(context, &color);
        shader.BindTexture(context, &normal);
    }
    if (auto* tess = dynamic_cast<TesselationShaderProgram*>(&shader)) {
        if (!displacement || !terrainNormal) {
            throw std::logic_error("Terrain requires displacement and normal maps");
        }
        tess->BindDomainTexture(context, displacement);
        if (!shadow) {
            tess->BindDomainTexture(context, terrainNormal);
        }
    }
}
