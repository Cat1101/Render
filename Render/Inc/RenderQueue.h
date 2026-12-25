#pragma once
#include <span>
#include <vector>
#include "RenderObject.h"
#include "FrustumCuller.h"
#include "RenderStats.h"

using DrawList = std::vector<const RenderObject*>;

struct RenderQueue {
    DrawList opaque, transparent, casters;
    void BuildView(std::span<const RenderObject> objects, const ViewData& view,
                   ViewStats& stats, bool culling, bool transparency);
    void BuildCasters(std::span<const RenderObject> objects, const XMFLOAT4X4& matrix,
                      PassStats& stats, bool culling, const BoundingSphere* range = nullptr);
};
