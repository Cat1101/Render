#pragma once
#include "ShadowPass.h"
#include "Skybox.h"
#include "Lights/DirectionLight.h"
#include "Lights/SpotLight.h"

struct RenderOptions {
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

struct OpaquePass { void Execute(RenderContext& context); };
struct TransparentPass { void Execute(RenderContext& context); };
struct SkyboxPass { void Execute(RenderContext& context, Skybox& sky); };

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
};

class ForwardRenderer {
public:
    explicit ForwardRenderer(GraphicsDevice& graphics);
    void Resize();
    void Render(const FrameData& frame);
    RenderOptions options;
    UINT SampleCount() const { return samples; }

private:
    void RenderView(Camera& camera, Skybox& sky, ViewTarget& target);
    void Composite();
    GraphicsDevice& graphics;
    UINT samples;
    RenderContext context;
    ShadowPass shadows;
    OpaquePass opaque;
    SkyboxPass skybox;
    TransparentPass transparent;
    ToneMapPass toneMap;
    UiPass ui;
};
