#include "Render/Inc/ForwardRenderer.h"
#include <algorithm>

namespace {
    UINT ChooseSamples(ID3D11Device* device, bool enabled) {
        if (!enabled) return 1;
        for (auto format : {RenderTarget::Format, DXGI_FORMAT_D32_FLOAT}) {
            UINT levels = 0;
            if (FAILED(device->CheckMultisampleQualityLevels(format, 4, &levels)) || !levels) {
                return 1;
            }
        }
        return 4;
    }
}

ForwardRenderer::ForwardRenderer(GraphicsDevice& graphics)
    : graphics(graphics), samples(ChooseSamples(graphics.GetDevice(), options.msaa)),
      context(graphics, samples), timer(graphics.GetDevice()), lights(graphics.GetDevice()),
      lightCulling(graphics.GetDevice()), toneMap(graphics) {}

void ForwardRenderer::Resize() {
    context.UnbindInputs();
    context.gpu->OMSetRenderTargets(0, nullptr, nullptr);
    samples = ChooseSamples(graphics.GetDevice(), options.msaa);
    context.resources.main = ViewTarget(graphics.GetDevice(), graphics.GetWidth(), graphics.GetHeight(), samples);
}

void OpaquePass::Execute(RenderContext& context, PassStats& stats, bool prepassed) {
    context.states.Apply(context.gpu, prepassed ? Pipeline::OpaqueEqual : Pipeline::Opaque);
    // LESS keeps the first mesh at tied depth. EQUAL shades all ties, so draw it last.
    auto& opaque = context.queue.opaque;
    if (prepassed) std::reverse(opaque.begin(), opaque.end());
    context.Draw(opaque, stats);
}

void SkyboxPass::Execute(RenderContext& context, Skybox& sky, PassStats& stats) {
    context.states.Apply(context.gpu, Pipeline::Sky);
    sky.Draw(context.gpu);
    stats.RecordDraw(sky.InputTriangles());
}

void TransparentPass::Execute(RenderContext& context, PassStats& stats) {
    context.states.Apply(context.gpu, Pipeline::Transparent);
    context.Draw(context.queue.transparent, stats);
}

void ForwardRenderer::RenderView(Camera& camera, const FrameData& frame, ViewTarget& target, ViewStats& stats) {
    const auto& viewport = target.color.Viewport();
    camera.SetViewport(UINT(viewport.Width), UINT(viewport.Height));
    const auto& view = camera.View();
    context.queue.BuildView(frame.objects, view, stats, options.culling, options.transparency);
    context.view.SetData(context.gpu, {view.viewProjection, view.direction, 0, view.position});
    if (options.depthPrePass) {
        depthPrePass.Execute(context, target.depth, stats);
        target.color.Bind(context.gpu, target.depth.ReadOnlyDSV());
    } else {
        target.color.Bind(context.gpu, target.depth.DSV());
        target.depth.Clear(context.gpu);
    }
    target.color.ClearColor(context.gpu);
    const bool main = &target == &context.resources.main;
    if (main) timer.BeginLighting(context.gpu);
    if (options.forwardPlus && options.depthPrePass) {
        lightCulling.Execute(context, view, target);
        stats.tilesX = target.grid.columns;
        stats.tilesY = target.grid.rows;
    } else {
        lightCulling.UseForward(context.gpu);
    }
    opaque.Execute(context, stats.opaque, options.depthPrePass);
    if (main) timer.EndLighting(context.gpu);
    // Opaque depth cannot bound lights affecting glass.
    lightCulling.UseForward(context.gpu);
    if (options.sky) skybox.Execute(context, frame.sky, stats.sky);
    if (options.transparency) transparent.Execute(context, stats.transparent);
    target.color.Resolve(context.gpu);
}

ToneMapPass::ToneMapPass(GraphicsDevice& graphics)
    : shader(graphics.GetDevice(), graphics.GetContext(), L"PostProcess.hlsl", "VS", "PS") {}

void ToneMapPass::Execute(RenderContext& context, ID3D11ShaderResourceView* source,
                          D3D11_VIEWPORT viewport, const RenderOptions& options, bool depth) {
    auto* gpu = context.gpu;
    context.states.Apply(gpu, Pipeline::Screen);
    context.pass.SetData(gpu, {options.exposure, options.toneMap, depth, 0});
    shader.ActivateShader(gpu);
    gpu->RSSetViewports(1, &viewport);
    gpu->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    gpu->PSSetShaderResources(0, 1, &source);
    gpu->Draw(3, 0);
    context.UnbindInputs();
}

void ForwardRenderer::Composite() {
    graphics.BindBackBuffer();
    auto viewport = graphics.GetViewport();
    auto& resources = context.resources;
    toneMap.Execute(context, resources.main.color.SRV(), viewport, options);
    context.stats.toneMap.RecordDraw(1);
    ui.Execute(context, toneMap, viewport, options);
    context.gpu->RSSetViewports(1, &viewport);
}

void UiPass::Execute(RenderContext& context, ToneMapPass& screen, D3D11_VIEWPORT viewport,
                     const RenderOptions& options) {
    auto& resources = context.resources;
    const float size = (std::min)(viewport.Width, viewport.Height) * 0.32f;
    if (options.preview) {
        D3D11_VIEWPORT inset{viewport.Width - size, 0, size, size * 9 / 16, 0, 1};
        screen.Execute(context, resources.secondary.color.SRV(), inset, options);
        context.stats.ui.RecordDraw(1);
    }
    if (options.shadows && options.debugDepth) {
        screen.Execute(context, resources.sun.SRV(), {0, 0, size, size, 0, 1}, options, true);
        context.stats.ui.RecordDraw(1);
    }
}

void ForwardRenderer::Render(const FrameData& frame) {
    context.stats = {};
    context.BindBuffers();
    FrameCB data{};
    data.time = frame.time;
    data.deltaTime = frame.delta;
    data.dirLight = frame.sun.GetLightShaderData();
    data.lightMatrix = frame.sun.GetViewProjectionMatrix();
    if (!options.direct) data.dirLight.intensity = 0;
    lights.UpdateGPU(context.gpu, data, frame.point, frame.extraPoints, frame.spots,
                     options.direct, options.headlights);
    context.stats.localLights = data.pointLightCount + data.spotLightCount;
    data.iblStrength = options.ibl ? 1.0f : 0.0f;
    const auto& projection = frame.point.GetShadowProjection();
    data.pointDepth = {projection._33, projection._43};
    data.shadows = options.shadows;
    timer.Begin(context.gpu, options.depthPrePass, options.forwardPlus && options.depthPrePass);
    context.frame.SetData(context.gpu, data);

    if (options.shadows) shadows.Execute(context, data.lightMatrix, frame.point, frame.objects, options.culling);
    lights.Bind(context.gpu);
    frame.sky.Environment().Bind();
    if (options.preview) RenderView(frame.secondary, frame, context.resources.secondary, context.stats.secondary);
    RenderView(frame.main, frame, context.resources.main, context.stats.main);
    Composite();
    timer.End(context.gpu);
}
