#include "Render/Inc/LightCullingPass.h"

void LightCullingPass::Execute(RenderContext& context, const ViewData& view, const ViewTarget& target) {
    auto* gpu = context.gpu;
    const auto& grid = target.grid;
    constants.SetData(gpu, {view.view, view.inverseProjection, UINT(view.viewport.Width),
                            UINT(view.viewport.Height), grid.columns, grid.samples,
                            LightGrid::MaxLights, LightGrid::TileSize, 1, 0});
    auto* cb = constants.Get();
    gpu->CSSetConstantBuffers(5, 1, &cb);
    auto* depth = target.depth.SRV();
    const bool msaa = grid.samples > 1;
    gpu->CSSetShaderResources(msaa ? 14 : 13, 1, &depth);
    ID3D11UnorderedAccessView* outputs[] = {grid.tiles.UAV(), grid.indices.UAV()};
    gpu->CSSetUnorderedAccessViews(0, 2, outputs, nullptr);
    (msaa ? multi : single).Dispatch(gpu, grid.columns, grid.rows);
    context.UnbindCompute();

    ID3D11ShaderResourceView* inputs[] = {grid.tiles.SRV(), grid.indices.SRV()};
    gpu->PSSetShaderResources(11, 2, inputs);
    gpu->PSSetConstantBuffers(5, 1, &cb);
}

void LightCullingPass::UseForward(ID3D11DeviceContext* gpu) {
    ID3D11ShaderResourceView* empty[2]{};
    gpu->PSSetShaderResources(11, 2, empty);
    constants.SetData(gpu, {});
    auto* cb = constants.Get();
    gpu->PSSetConstantBuffers(5, 1, &cb);
}
