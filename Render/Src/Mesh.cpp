#include "Render/Inc/Mesh.h"
#include <cmath>

Mesh::Mesh(ID3D11Device* device, LPCWSTR path,
           D3D11_PRIMITIVE_TOPOLOGY topology) : topology(topology) {
    std::vector<VERTEX> points;
    std::vector<UINT> triangles;
    ObjLoader::Load(path, points, triangles);
    Upload(device, points, triangles);
}

void Mesh::Draw(ID3D11DeviceContext* context) const {
    UINT stride = sizeof(VERTEX);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, vertices.GetAddressOf(), &stride, &offset);
    context->IASetIndexBuffer(indices.Get(), DXGI_FORMAT_R32_UINT, 0);
    context->IASetPrimitiveTopology(topology);
    context->DrawIndexed(count, 0, 0);
}

Mesh Mesh::Sphere(ID3D11Device* device) {
    constexpr UINT slices = 128, stacks = 64;
    std::vector<VERTEX> points;
    std::vector<UINT> triangles;
    for (UINT y = 0; y <= stacks; ++y) {
        float v = float(y) / stacks;
        float radius = std::sin(v * XM_PI);
        float height = std::cos(v * XM_PI);
        for (UINT x = 0; x <= slices; ++x) {
            float u = float(x) / slices;
            float s = std::sin(u * XM_2PI), c = std::cos(u * XM_2PI);
            XMFLOAT3 n{radius * s, height, -radius * c};
            points.push_back({n, {u, v}, n, {c, 0, s}, {height * s, -radius, -height * c}});
            if (y < stacks && x < slices) {
                UINT i = y * (slices + 1) + x;
                UINT j = i + slices + 1;
                triangles.insert(triangles.end(), {i, j, i + 1, i + 1, j, j + 1});
            }
        }
    }

    Mesh mesh;
    mesh.topology = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
    mesh.Upload(device, points, triangles);
    return mesh;
}

void Mesh::Upload(ID3D11Device* device, const std::vector<VERTEX>& points, const std::vector<UINT>& triangles) {
    BoundingBox::CreateFromPoints(box, points.size(), &points.front().position, sizeof(VERTEX));
    BoundingSphere::CreateFromPoints(sphere, points.size(), &points.front().position, sizeof(VERTEX));
    count = static_cast<UINT>(triangles.size());
    const auto upload = [&](const auto& data, UINT bind, ID3D11Buffer** out) {
        D3D11_BUFFER_DESC desc{};
        desc.Usage = D3D11_USAGE_IMMUTABLE;
        desc.ByteWidth = static_cast<UINT>(data.size() * sizeof(data.front()));
        desc.BindFlags = bind;
        D3D11_SUBRESOURCE_DATA init{data.data()};
        ThrowIfFailed(device->CreateBuffer(&desc, &init, out), "Mesh geometry");
    };
    upload(points, D3D11_BIND_VERTEX_BUFFER, vertices.GetAddressOf());
    upload(triangles, D3D11_BIND_INDEX_BUFFER, indices.GetAddressOf());
}
