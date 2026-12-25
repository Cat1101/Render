#pragma once
#include "Render/Inc/ConstantBufferTypes.h"
#include <cmath>
#include <stdexcept>

class SpotLight {
public:
    void SetTransform(XMFLOAT3 position, XMFLOAT3 direction) {
        auto vector = XMLoadFloat3(&direction);
        if (XMVectorGetX(XMVector3LengthSq(vector)) < 1e-8f)
            throw std::invalid_argument("Invalid spotlight direction");
        data.pos = position;
        XMStoreFloat3(&data.dir, XMVector3Normalize(vector));
    }

    void SetCone(float innerDegrees, float outerDegrees, float range) {
        if (!(innerDegrees >= 0 && innerDegrees < outerDegrees && outerDegrees < 90 && range > 0))
            throw std::invalid_argument("Invalid spotlight cone or range");
        data.innerCos = std::cos(XMConvertToRadians(innerDegrees));
        data.outerCos = std::cos(XMConvertToRadians(outerDegrees));
        data.range = range;
    }

    void SetColor(XMFLOAT3 color, float intensity) {
        data.color = color;
        data.intensity = intensity;
    }

    const SpotLightShaderData& GetLightShaderData() const { return data; }
private:
    SpotLightShaderData data;
};
