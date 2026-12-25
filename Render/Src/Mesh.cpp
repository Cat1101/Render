#include "Render/Inc/Mesh.h"
//
// Created by kotk4 on 12.10.2024.
//

Mesh::Mesh(ID3D11Device *dev, ID3D11DeviceContext *devcon, LPCWSTR fileName,
           DefaultMaterial* material, ShadowDefaultMaterial* shadowMaterial, D3D_PRIMITIVE_TOPOLOGY topology) {
    m_devcon = devcon;

    m_material = material;
    m_shadowMaterial = shadowMaterial;

    m_topology = topology;

    m_indexCount = ObjLoader::Load(dev, devcon, fileName, m_pVertexBuffer.GetAddressOf(),
                                   m_pIndexBuffer.GetAddressOf());
}

void Mesh::SetTransform(XMMATRIX transform) {
    XMStoreFloat4x4(&m_transform, transform);
}

void Mesh::Render(float dt, Camera* camera) {
    UINT vSize = sizeof(VERTEX);
    UINT vOffset = 0;

    m_devcon->IASetVertexBuffers(0, 1, m_pVertexBuffer.GetAddressOf(),
                                 &vSize, &vOffset);
    m_devcon->IASetIndexBuffer(m_pIndexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);

    m_devcon->IASetPrimitiveTopology(m_topology);

    m_material->Render(camera, m_transform);

    m_devcon->DrawIndexed(m_indexCount, 0, 0);
}

void Mesh::RenderShadow(const XMFLOAT4X4& lightMatrix) {
    UINT vSize = sizeof(VERTEX);
    UINT vOffset = 0;

    m_devcon->IASetVertexBuffers(0, 1, m_pVertexBuffer.GetAddressOf(),
                                 &vSize, &vOffset);
    m_devcon->IASetIndexBuffer(m_pIndexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);

    m_devcon->IASetPrimitiveTopology(m_topology);

    m_shadowMaterial->Render(lightMatrix, m_transform);

    m_devcon->DrawIndexed(m_indexCount, 0, 0);
}
