#include "Render/Inc/RenderQueue.h"
#include <algorithm>
#include <functional>

void RenderQueue::Build(std::span<const RenderObject> objects) {
    opaque.clear();
    transparent.clear();
    casters.clear();
    for (const auto& object : objects) {
        if (!object.visible) continue;
        auto& list = object.material->Transparent() ? transparent : opaque;
        list.push_back(&object);
        if (object.castsShadow) casters.push_back(&object);
    }
    const auto byMaterial = [](auto* a, auto* b) {
        return std::less<>{}(a->material, b->material);
    };
    std::sort(opaque.begin(), opaque.end(), byMaterial);
    std::sort(casters.begin(), casters.end(), byMaterial);
}

void RenderQueue::SortTransparent(XMFLOAT3 eye) {
    const auto distance = [&](const RenderObject* object) {
        auto position = XMLoadFloat4x4(&object->world).r[3];
        return XMVectorGetX(XMVector3LengthSq(position - XMLoadFloat3(&eye)));
    };
    std::sort(transparent.begin(), transparent.end(), [&](auto* a, auto* b) {
        return distance(a) > distance(b);
    });
}
