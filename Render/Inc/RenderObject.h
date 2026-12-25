#pragma once
#include "Material.h"
#include "Mesh.h"

struct RenderObject {
    const Mesh* mesh;
    const Material* material;
    XMFLOAT4X4 world;
    bool castsShadow = true;
    bool visible = true;
    bool receivesShadow = true;

    RenderObject(const Mesh& mesh, const Material& material, FXMMATRIX transform, bool casts = true)
        : mesh(&mesh), material(&material), castsShadow(casts) {
        XMStoreFloat4x4(&world, transform);
    }
};
