#pragma once
#include "Material.h"
#include "Mesh.h"

class RenderObject {
public:
    const Material* material;
    bool castsShadow = true;
    bool visible = true;
    bool receivesShadow = true;

    RenderObject(const Mesh& mesh, const Material& material, FXMMATRIX transform, bool casts = true)
        : material(&material), castsShadow(casts), mesh(&mesh) {
        SetWorld(transform);
    }

    void SetWorld(FXMMATRIX transform) {
        XMStoreFloat4x4(&world, transform);
        mesh->LocalBox().Transform(box, transform);
        mesh->LocalSphere().Transform(sphere, transform);

        // DirectXCollision scales by the longest basis vector. For shear use the enclosing AABB.
        for (int i = 0; i < 3; ++i) {
            const auto dot = XMVector3Dot(transform.r[i], transform.r[(i + 1) % 3]);
            if (XMVectorGetX(XMVectorAbs(dot)) > 1e-6f) {
                BoundingSphere::CreateFromBoundingBox(sphere, box);
                break;
            }
        }
        if (mesh->Tessellated()) {
            // TerrainPosition applies 1.5 * UNORM - 1 along world Y.
            box.Center.y -= 0.25f;
            box.Extents.y += 0.75f;
            sphere.Center.y -= 0.25f;
            sphere.Radius += 0.75f;
        }
    }

    const Mesh& Geometry() const { return *mesh; }
    const XMFLOAT4X4& World() const { return world; }
    const BoundingBox& WorldBox() const { return box; }
    const BoundingSphere& WorldSphere() const { return sphere; }

private:
    const Mesh* mesh;
    XMFLOAT4X4 world;
    BoundingBox box;
    BoundingSphere sphere;
};
