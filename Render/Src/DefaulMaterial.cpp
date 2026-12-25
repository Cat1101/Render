#include "Render/Inc/DefaultMaterial.h"
//
// Created by kotk4 on 31.08.2024.
//

DefaultMaterial::DefaultMaterial(ID3D11Device* dev, ID3D11DeviceContext* devcon, ShaderProgram* pShader,
                                 UINT texCount, Texture** ppTextures)
    : m_transformCBuffer(dev),
      m_lightCBuffer(dev),
      m_devcon(devcon),
      m_shader(pShader)
{
    for (UINT i = 0; i < texCount; ++i) {
        m_textures.push_back(*ppTextures++);
    }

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

    m_shader->SetInputLayout(dev, devcon, ied, std::size(ied));
}

void DefaultMaterial::BindTextures() {
    for(Texture* texture : m_textures){
        m_shader->BindTexture(m_devcon, texture);
    }
}

void DefaultMaterial::Render(Camera* camera, XMFLOAT4X4 modelTransform) {
    DefaultLitVertexCB defaultVertexCb;
    DefaultLightingCB defaultLightingCb{};

    defaultVertexCb.modelTransform = modelTransform;
    defaultVertexCb.cameraMatrix = camera->GetCameraMatrix();
    defaultVertexCb.viewDir = camera->GetCameraDirection();

    if (m_dirLightSource) {
        defaultVertexCb.lightMatrix = m_dirLightSource->GetViewProjectionMatrix();
        defaultLightingCb.dirLight = m_dirLightSource->GetLightShaderData();
    }

    defaultLightingCb.pointLightCount = static_cast<UINT>(m_pointLightsSource.size());
    if (!m_pointLightsSource.empty()) {
        const auto projection = m_pointLightsSource.front()->GetShadowProjection();
        defaultLightingCb.pointDepth = {projection._33, projection._43};
    }
    for (std::size_t i = 0; i < m_pointLightsSource.size(); ++i) {
        defaultLightingCb.pointLights[i] = m_pointLightsSource[i]->GetLightShaderData();
    }

    m_transformCBuffer.SetData(m_devcon, defaultVertexCb);
    m_lightCBuffer.SetData(m_devcon, defaultLightingCb);

    m_shader->ActivateShader(m_devcon);
    BindTextures();
    m_shader->VSSetConstantBuffer(m_devcon, 0, m_transformCBuffer.Get());
    m_shader->PSSetConstantBuffer(m_devcon, 1, m_lightCBuffer.Get());
}

void DefaultMaterial::SetDirLightSource(DirectionLight* dirLightSource) {
    m_dirLightSource = dirLightSource;
}

void DefaultMaterial::AddPointLightSource(PointLight *pointLightSource) {
    if (m_pointLightsSource.size() >= DefaultLightingCB::MaxPointLights) {
        throw std::length_error("Too many point lights for DefaultLightingCB");
    }
    m_pointLightsSource.push_back(pointLightSource);
}
