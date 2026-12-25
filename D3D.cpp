#include "D3D.h"
#include <memory>
#include "Game/Inc/DemoScene.h"

namespace {
    GraphicsDevice graphics;
    std::unique_ptr<ForwardRenderer> renderer;
    std::unique_ptr<DemoScene> scene;
}

void D3D_Init(HWND hwnd) {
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
    scene->Resize(float(graphics.GetWidth()) / graphics.GetHeight());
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
    if (!scene->grid) scene->player.Update(dt);
    renderer->Render(scene->Frame(dt));
    graphics.Present();
}

void D3D_Clean() {
    scene.reset();
    renderer.reset();
    graphics.Shutdown();
}
