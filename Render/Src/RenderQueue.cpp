#include "Render/Inc/RenderQueue.h"
#include <algorithm>
#include <functional>

namespace {
    bool ByMaterial(const RenderObject* a, const RenderObject* b) {
        return std::less<>{}(a->material, b->material);
    }

    void Submit(const RenderObject& object, bool keep, DrawList& list, PassStats& stats) {
        ++stats.objects;
        if (keep) {
            list.push_back(&object);
            ++stats.visible;
        } else {
            ++stats.culled;
        }
    }
}

void RenderQueue::BuildView(std::span<const RenderObject> objects, const ViewData& view,
                            ViewStats& stats, bool culling, bool transparency) {
    opaque.clear();
    transparent.clear();
    const FrustumCuller volume(view.frustum);
    for (const auto& object : objects) {
        if (!object.visible) continue;
        const bool alpha = object.material->Transparent();
        if (alpha && !transparency) continue;
        Submit(object, !culling || volume.Intersects(object.WorldBox()),
               alpha ? transparent : opaque, alpha ? stats.transparent : stats.opaque);
    }
    std::stable_sort(opaque.begin(), opaque.end(), ByMaterial);
    const auto distance = [&](const RenderObject* object) {
        const auto position = XMLoadFloat4x4(&object->World()).r[3];
        return XMVectorGetX(XMVector3LengthSq(position - XMLoadFloat3(&view.position)));
    };
    std::stable_sort(transparent.begin(), transparent.end(), [&](auto* a, auto* b) {
        return distance(a) > distance(b);
    });
}

void RenderQueue::BuildCasters(std::span<const RenderObject> objects, const XMFLOAT4X4& matrix,
                               PassStats& stats, bool culling, const BoundingSphere* range) {
    casters.clear();
    const FrustumCuller volume(matrix);
    for (const auto& object : objects) {
        if (!object.visible || !object.castsShadow) continue;
        const auto& box = object.WorldBox();
        const bool keep = !culling || ((!range || range->Intersects(box)) && volume.Intersects(box));
        Submit(object, keep, casters, stats);
    }
    std::stable_sort(casters.begin(), casters.end(), ByMaterial);
}
