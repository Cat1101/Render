#include "Render/Inc/DepthPrePass.h"

void DepthPrePass::Execute(RenderContext& context, const DepthBuffer& depth, ViewStats& stats) const {
    depth.BindAndClear(context.gpu);
    context.states.Apply(context.gpu, Pipeline::DepthOnly);
    context.gpu->PSSetShader(nullptr, nullptr, 0);
    // Reuse visibility, material order and camera constants from the forward view.
    stats.depth = stats.opaque;
    context.Draw(context.queue.opaque, stats.depth, RenderPassType::DepthOnly);
}
