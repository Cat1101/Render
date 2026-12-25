#include "D3D.h"
#include <memory>
#include <cstdio>
#include "Game/Inc/DemoScene.h"

namespace {
    HWND window;
    GraphicsDevice graphics;
    std::unique_ptr<ForwardRenderer> renderer;
    std::unique_ptr<DemoScene> scene;
}

void D3D_Init(HWND hwnd) {
    window = hwnd;
    graphics.Initialize(hwnd);
    renderer = std::make_unique<ForwardRenderer>(graphics);
    scene = std::make_unique<DemoScene>(
        graphics.GetDevice(), graphics.GetContext(), graphics.GetWidth(), graphics.GetHeight());
}

void D3D_Resize(UINT width, UINT height) {
    if (!scene || !width || !height ||
        (width == graphics.GetWidth() && height == graphics.GetHeight())) return;
    graphics.Resize(width, height);
    renderer->Resize();
    scene->Resize(graphics.GetWidth(), graphics.GetHeight());
}

void D3D_Render(float dt) {
    auto& options = renderer->options;
    scene->Toggle(DIK_F1, options.debugDepth);
    scene->Toggle(DIK_F2, options.preview);
    scene->Toggle(DIK_F3, options.shadows);
    scene->Toggle(DIK_F4, options.toneMap);
    if (scene->Toggle(DIK_F5, options.msaa)) renderer->Resize();
    scene->Toggle(DIK_F6, options.sky);
    scene->Toggle(DIK_F7, options.transparency);
    scene->Toggle(DIK_F8, scene->objects[1].castsShadow);
    bool grid = scene->grid;
    if (scene->Toggle(DIK_F9, grid)) scene->SetGrid(grid);
    scene->Toggle(DIK_F10, options.direct);
    scene->Toggle(DIK_F11, options.ibl);
    scene->Toggle(DIK_F12, options.headlights);
    scene->Toggle(DIK_T, options.forwardPlus);
    scene->Toggle(DIK_L, scene->manyLights);
    scene->Toggle(DIK_P, options.depthPrePass);
    scene->Toggle(DIK_C, options.culling);
    if (!scene->grid) scene->player.Update(dt);
    renderer->Render(scene->Frame(dt));
    static ULONGLONG nextUpdate = 0;
    const auto now = GetTickCount64();
    if (now >= nextUpdate) {
        const auto main = renderer->Stats().main.Total();
        const auto total = renderer->Stats().Total();
        const auto timing = renderer->LatestGpuTime();
        const bool tiled = options.forwardPlus && options.depthPrePass;
        const auto gpu = timing.frame && timing.tiled == tiled && timing.prepass == options.depthPrePass
            ? std::format("{:.2f} ms (opaque {:.2f})", timing.milliseconds, timing.lightingMs) : "pending";
        char title[240];
        sprintf_s(title, "%s [T] | %u lights [L] | Prepass [P] %s | GPU %s | Culling [C] %s | Main %u/%u (%u culled) | Frame %u draws, "
                         "%llu input triangles (%llu patches)",
                  tiled ? "Forward+" : "Forward", renderer->Stats().localLights,
                  options.depthPrePass ? "on" : "off", gpu.c_str(),
                  options.culling ? "on" : "off", main.visible, main.objects, main.culled,
                  total.drawCalls, total.triangles, total.patches);
        SetWindowTextA(window, title);
        nextUpdate = now + 250;
    }
    graphics.Present();
}

void D3D_Clean() {
    scene.reset();
    renderer.reset();
    graphics.Shutdown();
}
