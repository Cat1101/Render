#pragma once
#include "Camera.h"
#include <array>

class FrustumCuller {
public:
    explicit FrustumCuller(const BoundingFrustum& frustum) {
        frustum.GetPlanes(&planes[0], &planes[1], &planes[2], &planes[3], &planes[4], &planes[5]);
    }

    // Row-vector D3D clip inequalities, including orthographic shadow projections.
    explicit FrustumCuller(const XMFLOAT4X4& viewProjection) {
        const auto columns = XMMatrixTranspose(XMLoadFloat4x4(&viewProjection));
        const auto* c = columns.r;
        planes = {-c[2], c[2] - c[3], -c[0] - c[3], c[0] - c[3], -c[1] - c[3], c[1] - c[3]};
        for (auto& plane : planes) plane = XMPlaneNormalize(plane);
    }

    bool Intersects(const BoundingBox& box) const {
        // Keep touching boxes and a small margin for floating-point roundoff.
        const auto center = XMLoadFloat3(&box.Center);
        const auto extents = XMLoadFloat3(&box.Extents);
        for (const auto& plane : planes) {
            const auto radius = XMVector3Dot(extents, XMVectorAbs(plane));
            if (XMVectorGetX(XMPlaneDotCoord(plane, center) - radius) > 0.0001f) return false;
        }
        return true;
    }

private:
    std::array<XMVECTOR, 6> planes;
};
