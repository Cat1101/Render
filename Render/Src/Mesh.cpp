#include "Render/Inc/Mesh.h"

Mesh::Mesh(ID3D11Device* device, ID3D11DeviceContext* context, LPCWSTR path,
           D3D11_PRIMITIVE_TOPOLOGY topology) : topology(topology) {
    count = ObjLoader::Load(device, context, path, vertices.GetAddressOf(), indices.GetAddressOf());
}

void Mesh::Draw(ID3D11DeviceContext* context) const {
    UINT stride = sizeof(VERTEX);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, vertices.GetAddressOf(), &stride, &offset);
    context->IASetIndexBuffer(indices.Get(), DXGI_FORMAT_R32_UINT, 0);
    context->IASetPrimitiveTopology(topology);
    context->DrawIndexed(count, 0, 0);
}
