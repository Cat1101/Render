#pragma once
#include <span>
#include <vector>
#include "RenderObject.h"

using DrawList = std::vector<const RenderObject*>;

struct RenderQueue {
    DrawList opaque, transparent, casters;
    void Build(std::span<const RenderObject> objects);
    void SortTransparent(XMFLOAT3 eye);
};
