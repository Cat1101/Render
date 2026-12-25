#include "Render/Inc/ShadowPass.h"

void ShadowPass::Execute(RenderContext& context, const XMFLOAT4X4& sun, const PointLight& point,
                         std::span<const RenderObject> objects, bool culling) {
    auto* gpu = context.gpu;
    context.UnbindInputs();
    context.states.Apply(gpu, Pipeline::Shadow);
    const auto draw = [&](DepthBuffer& depth, UINT face, const XMFLOAT4X4& matrix,
                          PassStats& stats, const BoundingSphere* range = nullptr) {
        context.queue.BuildCasters(objects, matrix, stats, culling, range);
        depth.BindAndClear(gpu, face);
        context.view.SetData(gpu, {matrix});
        context.Draw(context.queue.casters, stats, RenderPassType::Shadow);
    };
    draw(context.resources.sun, 0, sun, context.stats.sun);
    const auto light = point.GetLightShaderData();
    const BoundingSphere range(light.pos, light.range);
    const auto faces = point.GetShadowMatrices();
    for (UINT face = 0; face < faces.size(); ++face) {
        draw(context.resources.cube, face, faces[face], context.stats.cube[face], &range);
    }
    gpu->OMSetRenderTargets(0, nullptr, nullptr);
    ID3D11ShaderResourceView* maps[] = {context.resources.sun.SRV(), context.resources.cube.SRV()};
    gpu->PSSetShaderResources(7, 2, maps);
}
