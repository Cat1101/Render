#include "Skybox.h"
#include "Render/Inc/DxUtils.h"
//
// Created by kotk4 on 04.10.2024.
//
Skybox::Skybox(ID3D11Device *dev, ID3D11DeviceContext *devcon, LPCWSTR textureFileName)
    : m_shader(dev, devcon, L"skybox.hlsl", "VS", "PS"),
      m_texture(dev, textureFileName, 0)
{
    D3D11_RASTERIZER_DESC rd;
    ZeroMemory(&rd, sizeof(D3D11_RASTERIZER_DESC));
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    ThrowIfFailed(dev->CreateRasterizerState(&rd, m_rasterizerState.GetAddressOf()),
                  "CreateRasterizerState (skybox)");

    D3D11_DEPTH_STENCIL_DESC dsDesc;
    ZeroMemory(&dsDesc, sizeof(D3D11_DEPTH_STENCIL_DESC));
    dsDesc.DepthEnable = true;
    dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dsDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    ThrowIfFailed(dev->CreateDepthStencilState(&dsDesc, m_depthStencilState.GetAddressOf()),
                  "CreateDepthStencilState (skybox)");

    m_indexCount = ObjLoader::Load(dev, devcon, L"skybox.obj", m_pVBuffer.GetAddressOf(),
                                   m_pIBuffer.GetAddressOf());

    Texture* texture = &m_texture;
    m_material = std::make_unique<UnlitDefaultMaterial>(dev, devcon, &m_shader, 1, &texture);
}

void Skybox::Render(ID3D11DeviceContext *devcon, Camera* camera) {
    XMFLOAT4X4 transform{};
    XMStoreFloat4x4(&transform, XMMatrixIdentity());

    devcon->OMSetDepthStencilState(m_depthStencilState.Get(), 0);
    devcon->RSSetState(m_rasterizerState.Get());

    m_material->Render(camera, transform);

    UINT vSize = sizeof(VERTEX);
    UINT vOffset = 0;
    devcon->IASetVertexBuffers(0, 1, m_pVBuffer.GetAddressOf(), &vSize, &vOffset);
    devcon->IASetIndexBuffer(m_pIBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);

    devcon->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    devcon->DrawIndexed(m_indexCount, 0, 0);
}
