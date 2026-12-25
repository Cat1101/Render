#include "Render/Inc/Camera.h"
#include <cmath>
#include <stdexcept>

Camera::Camera(UINT width, UINT height, float fov, float nearZ, float farZ)
    : fov(XMConvertToRadians(fov)) {
    if (!(width && height && nearZ > 0 && farZ > nearZ && fov > 0 && fov < 180))
        throw std::invalid_argument("Invalid camera projection");
    data.nearZ = nearZ;
    data.farZ = farZ;
    data.position = {0, 0, -0.9f};
    data.direction = {0, 0, 1};
    SetViewport(width, height);
}

void Camera::SetViewport(UINT width, UINT height) {
    if (!width || !height || (data.viewport.Width == width && data.viewport.Height == height)) return;
    data.viewport = {0, 0, float(width), float(height), 0, 1};
    Update();
}

void Camera::SetTransform(XMFLOAT3 position, XMFLOAT3 viewDirection) {
    const auto direction = XMLoadFloat3(&viewDirection);
    if (XMVectorGetX(XMVector3LengthSq(direction)) < 1e-10f)
        throw std::invalid_argument("Camera direction must be nonzero");
    data.position = position;
    XMStoreFloat3(&data.direction, XMVector3Normalize(direction));
    Update();
}

void Camera::Update() {
    const auto up = std::abs(data.direction.y) > 0.9999f ? g_XMIdentityR2 : g_XMIdentityR1;
    const auto view = XMMatrixLookToLH(XMLoadFloat3(&data.position), XMLoadFloat3(&data.direction), up);
    const auto projection = XMMatrixPerspectiveFovLH(fov, data.viewport.Width / data.viewport.Height,
                                                      data.nearZ, data.farZ);
    const auto inverseView = XMMatrixInverse(nullptr, view);
    XMStoreFloat4x4(&data.view, view);
    XMStoreFloat4x4(&data.projection, projection);
    XMStoreFloat4x4(&data.viewProjection, view * projection);
    XMStoreFloat4x4(&data.inverseView, inverseView);
    XMStoreFloat4x4(&data.inverseProjection, XMMatrixInverse(nullptr, projection));
    XMStoreFloat4x4(&data.inverseViewProjection, XMMatrixInverse(nullptr, view * projection));

    BoundingFrustum local;
    BoundingFrustum::CreateFromMatrix(local, projection);
    local.Near = data.nearZ;
    local.Far = data.farZ;
    local.Transform(data.frustum, inverseView);
}
