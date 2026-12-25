#pragma once
#include "DxUtils.h"
#include "ObjLoader.h"

class Mesh {
public:
    Mesh(ID3D11Device* device, ID3D11DeviceContext* context, LPCWSTR path,
         D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    void Draw(ID3D11DeviceContext* context) const;
private:
    ComPtr<ID3D11Buffer> vertices, indices;
    UINT count;
    D3D11_PRIMITIVE_TOPOLOGY topology;
};
