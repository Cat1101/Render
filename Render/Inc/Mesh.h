//
// Created by kotk4 on 12.10.2024.
//

#ifndef RENDER_MESH_H
#define RENDER_MESH_H

#include "DxUtils.h"
#include "d3d11.h"
#include "ObjLoader.h"
#include "DefaultMaterial.h"
#include "ShadowDefaultMaterial.h"

class Mesh{
private:
    ComPtr<ID3D11Buffer> m_pVertexBuffer;
    ComPtr<ID3D11Buffer> m_pIndexBuffer;
    UINT m_indexCount = 0;

    DefaultMaterial* m_material;
    ShadowDefaultMaterial* m_shadowMaterial;

    XMFLOAT4X4 m_transform{};

    D3D_PRIMITIVE_TOPOLOGY m_topology;

    ID3D11DeviceContext* m_devcon;
public:
    Mesh(ID3D11Device* dev, ID3D11DeviceContext* devcon, LPCWSTR fileName, DefaultMaterial* material, ShadowDefaultMaterial* shadowMaterial, D3D_PRIMITIVE_TOPOLOGY topology);

    void SetTransform(XMMATRIX transform);
    void Render(float dt, Camera* camera);
    void RenderShadow(const XMFLOAT4X4& lightMatrix);
};

#endif //RENDER_MESH_H
