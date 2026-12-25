#pragma once
#include "RenderContext.h"
#include "Lights/PointLight.h"

struct ShadowPass {
    void Execute(RenderContext& context, const XMFLOAT4X4& sun, const PointLight& point,
                 std::span<const RenderObject> objects, bool culling);
};
