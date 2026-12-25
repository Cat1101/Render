#pragma once
#include <d3d11.h>
#include <DirectXCollision.h>

using namespace DirectX;

struct ViewData {
    XMFLOAT4X4 view, projection, viewProjection;
    XMFLOAT4X4 inverseView, inverseProjection, inverseViewProjection;
    XMFLOAT3 position, direction;
    float nearZ, farZ;
    D3D11_VIEWPORT viewport;
    BoundingFrustum frustum;
};

class Camera {
public:
    Camera(UINT width, UINT height, float fov, float nearZ, float farZ);
    void SetTransform(XMFLOAT3 position, XMFLOAT3 viewDirection);
    void SetViewport(UINT width, UINT height);

    const ViewData& View() const { return data; }
    XMFLOAT4X4 GetCameraMatrix() const { return data.viewProjection; }
    XMFLOAT3 GetCameraDirection() const { return data.direction; }
    XMFLOAT3 GetPosition() const { return data.position; }

private:
    void Update();
    ViewData data{};
    float fov;
};
