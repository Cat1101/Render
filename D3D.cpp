#include "D3D.h"

#include <memory>
#include <d3d11.h>
#include "Render/Inc/DxUtils.h"
#include "Render/Inc/Mesh.h"
#include "Render/Inc/ShadowPass.h"
#include "Render/Inc/ShadowTesselationMaterial.h"
#include "Render/Inc/TesselationDefaultLitMaterial.h"
#include "Skybox.h"
#include "Game/Inc/FirstPlayerController.h"
#include "Render/Inc/GraphicsDevice.h"

using namespace DirectX;

namespace {
    GraphicsDevice graphics;

    // Members are destroyed in reverse order. Meshes borrow materials,
    // and materials borrow shaders, lights and textures.
    struct SceneResources {
        Camera camera;
        FirstPlayerController player;
        DirectionLight dirLight;
        PointLight pointLight;
        float angle = 0.0f;

        TesselationShaderProgram terrainShader;
        ShaderProgram defaultShader;
        TesselationShaderProgram terrainShadowShader;
        ShaderProgram shadowShader;

        Texture moss;
        Texture mossNormal;
        Texture bricks;
        Texture bricksNormal;
        Texture displacement;
        Texture terrainNormal;
        ShadowPass shadows;
        ComPtr<ID3D11RasterizerState> opaqueRasterizer;

        std::unique_ptr<ShadowTesselationMaterial> terrainShadowMaterial;
        std::unique_ptr<ShadowDefaultMaterial> boxShadowMaterial;
        std::unique_ptr<TesselationDefaultLitMaterial> terrainMaterial;
        std::unique_ptr<DefaultMaterial> boxMaterial;
        std::unique_ptr<Mesh> terrain;
        std::unique_ptr<Mesh> box;
        Skybox skybox;

        SceneResources(ID3D11Device* device, ID3D11DeviceContext* context, UINT width, UINT height)
            : camera(width, height, 59.0f, 0.1f, 300.0f),
              player(&camera, {0.0f, 3.1f, -5.5f}, {0.0f, -0.50f, 1.0f}),
              terrainShader(device, context, L"hs.hlsl", "VShader", "PShader", "HShader", "DShader"),
              defaultShader(device, context, L"shaders1.hlsl", "VShader", "PShader"),
              terrainShadowShader(device, context, L"ShadowTesselation.hlsl",
                                  "VShader", nullptr, "HShader", "DShader"),
              shadowShader(device, context, L"shadow_render.hlsl", "VShader", nullptr),
              moss(device, context, "moss_a.jpg", 0, Texture::Usage::Albedo),
              mossNormal(device, context, "moss_n.jpg", 1),
              bricks(device, context, "bricks_diff.jpg", 0, Texture::Usage::Albedo),
              bricksNormal(device, context, "bricks_n.jpg", 1),
              displacement(device, context, "heightmap.png", 0, Texture::Usage::TerrainMap),
              terrainNormal(device, context, "normalmap.PNG", 1, Texture::Usage::TerrainMap),
              shadows(device),
              skybox(device, context, L"skybox.dds")
        {
            D3D11_RASTERIZER_DESC rasterizer{};
            rasterizer.FillMode = D3D11_FILL_SOLID;
            // ObjLoader mirrors Z without reversing the triangle indices.
            rasterizer.CullMode = D3D11_CULL_FRONT;
            rasterizer.DepthClipEnable = TRUE;
            rasterizer.MultisampleEnable = TRUE;
            ThrowIfFailed(device->CreateRasterizerState(&rasterizer, opaqueRasterizer.GetAddressOf()),
                          "CreateRasterizerState (opaque)");

            dirLight.SetDirection({0.65f, -0.65f, -0.8f});
            dirLight.SetColor({1.0f, 0.98f, 0.92f}, {0.08f, 0.08f, 0.08f}, {0.1f, 0.1f, 0.1f});
            pointLight.SetPosition({2.6f, 2.5f, -0.75f});
            pointLight.SetColor({2.0f, 1.8f, 1.6f}, {0.08f, 0.08f, 0.08f}, {0.8f, 0.8f, 0.8f});
            pointLight.SetAttenuationCoefficients(0.3f, 0.18f);

            Texture* terrainTextures[] = {&moss, &mossNormal};
            Texture* boxTextures[] = {&bricks, &bricksNormal};
            Texture* domainTextures[] = {&displacement, &terrainNormal};

            terrainShadowMaterial = std::make_unique<ShadowTesselationMaterial>(
                device, context, &terrainShadowShader, 0, nullptr, 1, domainTextures);
            boxShadowMaterial = std::make_unique<ShadowDefaultMaterial>(
                device, context, &shadowShader, 0, nullptr);
            terrainMaterial = std::make_unique<TesselationDefaultLitMaterial>(
                device, context, &terrainShader, 2, terrainTextures, 2, domainTextures);
            boxMaterial = std::make_unique<DefaultMaterial>(
                device, context, &defaultShader, 2, boxTextures);

            terrainMaterial->SetDirLightSource(&dirLight);
            terrainMaterial->AddPointLightSource(&pointLight);
            boxMaterial->SetDirLightSource(&dirLight);
            boxMaterial->AddPointLightSource(&pointLight);

            terrain = std::make_unique<Mesh>(
                device, context, L"plane.obj", terrainMaterial.get(), terrainShadowMaterial.get(),
                D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST);
            box = std::make_unique<Mesh>(
                device, context, L"unt.obj", boxMaterial.get(), boxShadowMaterial.get(),
                D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        }
    };

    std::unique_ptr<SceneResources> scene;
}

void D3D_Init(HWND hwnd)
{
    graphics.Initialize(hwnd);
    scene = std::make_unique<SceneResources>(
        graphics.GetDevice(), graphics.GetContext(), graphics.GetWidth(), graphics.GetHeight());
}

void D3D_Resize(UINT width, UINT height)
{
    if (!scene || !width || !height) {
        return;
    }
    graphics.Resize(width, height);
    scene->camera.SetAspectRatio(static_cast<float>(graphics.GetWidth()) / graphics.GetHeight());
}

void D3D_Render(float dt)
{
    auto* context = graphics.GetContext();
    scene->player.Update(dt);

    scene->angle += dt * 15.0f;
    const auto rotation = XMMatrixRotationY(XMConvertToRadians(scene->angle));
    scene->terrain->SetTransform(XMMatrixMultiply(rotation, XMMatrixScaling(1.0f, 1.0f, 1.25f)));

    scene->box->SetTransform(XMMatrixRotationY(-0.25f));

    Mesh* casters[] = {scene->terrain.get(), scene->box.get()};
    scene->shadows.Render(context, scene->dirLight, scene->pointLight, casters);

    constexpr float background[] = {1.0f, 1.0f, 1.0f, 1.0f};
    graphics.BindBackBuffer();
    graphics.ClearBackBuffer(background);
    graphics.ClearDepthBuffer();
    context->RSSetState(scene->opaqueRasterizer.Get());
    context->OMSetDepthStencilState(nullptr, 0);
    context->OMSetBlendState(nullptr, nullptr, 0xffffffff);
    scene->shadows.BindForLighting(context);
    scene->terrain->Render(dt, &scene->camera);
    scene->box->Render(dt, &scene->camera);
    scene->skybox.Render(context, &scene->camera);

    graphics.Present();
}

void D3D_Clean()
{
    scene.reset();
    graphics.Shutdown();
}
