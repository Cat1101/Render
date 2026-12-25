#pragma once
#include "ShadowPass.h"
#include "DepthPrePass.h"
#include "GpuTimer.h"
#include "LightManager.h"
#include "LightCullingPass.h"
#include "Skybox.h"
#include "Lights/DirectionLight.h"
#include "Lights/SpotLight.h"

struct RenderOptions {
    bool forwardPlus = true;
    bool depthPrePass = true;
    bool culling = true;
    bool direct = true;
    bool ibl = true;
    bool headlights = true;
    bool shadows = true;
    bool sky = true;
    bool transparency = true;
    bool toneMap = true;
    bool preview = false;
    bool debugDepth = false;
    bool msaa = true;
    float exposure = 1.25f;
};

struct OpaquePass { void Execute(RenderContext& context, PassStats& stats, bool prepassed); };
struct TransparentPass { void Execute(RenderContext& context, PassStats& stats); };
struct SkyboxPass { void Execute(RenderContext& context, Skybox& sky, PassStats& stats); };

class ToneMapPass {
public:
    explicit ToneMapPass(GraphicsDevice& graphics);
    void Execute(RenderContext& context, ID3D11ShaderResourceView* source,
                 D3D11_VIEWPORT viewport, const RenderOptions& options, bool depth = false);
private:
    ShaderProgram shader;
};

struct UiPass {
    void Execute(RenderContext& context, ToneMapPass& screen, D3D11_VIEWPORT viewport,
                 const RenderOptions& options);
};

struct FrameData {
    std::span<const RenderObject> objects;
    DirectionLight& sun;
    PointLight& point;
    std::span<const SpotLight> spots;
    Camera& main;
    Camera& secondary;
    Skybox& sky;
    float time, delta;
    std::span<const PointLightShaderData> extraPoints{};
};

class ForwardRenderer {
public:
    explicit ForwardRenderer(GraphicsDevice& graphics);
    void Resize();
    void Render(const FrameData& frame);
    RenderOptions options;
    const RenderStats& Stats() const { return context.stats; }
    GpuTime LatestGpuTime() { return timer.Poll(context.gpu); }
    const LightGrid& MainGrid() const { return context.resources.main.grid; }
    UINT SampleCount() const { return samples; }

private:
    void RenderView(Camera& camera, const FrameData& frame, ViewTarget& target, ViewStats& stats);
    void Composite();
    GraphicsDevice& graphics;
    UINT samples;
    RenderContext context;
    GpuTimer timer;
    LightManager lights;
    LightCullingPass lightCulling;
    ShadowPass shadows;
    DepthPrePass depthPrePass;
    OpaquePass opaque;
    SkyboxPass skybox;
    TransparentPass transparent;
    ToneMapPass toneMap;
    UiPass ui;
};
