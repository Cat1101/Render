#pragma once
#include "DxUtils.h"
#include "ObjLoader.h"
#include <DirectXCollision.h>

class Mesh {
public:
    Mesh(ID3D11Device* device, LPCWSTR path,
         D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    static Mesh Sphere(ID3D11Device* device);
    void Draw(ID3D11DeviceContext* context) const;
    const BoundingBox& LocalBox() const { return box; }
    const BoundingSphere& LocalSphere() const { return sphere; }
    UINT InputTriangles() const { return count / 3; }
    bool Tessellated() const { return topology == D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST; }
private:
    void Upload(ID3D11Device* device, const std::vector<VERTEX>& points, const std::vector<UINT>& triangles);
    BoundingBox box;
    BoundingSphere sphere;
    Mesh() = default;
    ComPtr<ID3D11Buffer> vertices, indices;
    UINT count;
    D3D11_PRIMITIVE_TOPOLOGY topology;
};
