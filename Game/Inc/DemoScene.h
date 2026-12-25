#pragma once
#include <cmath>
#include "Render/Inc/ForwardRenderer.h"
#include "Game/Inc/FirstPlayerController.h"

struct DemoScene {
    Camera secondary{512, 288, 60, 0.1f, 300};
    Camera camera;
    FirstPlayerController player;
    DirectionLight dirLight;
    PointLight pointLight;
    float time = 0.0f;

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
    ShaderTechnique terrainTechnique, regularTechnique;
    Material ground, brick, glass;
    Mesh terrain, tower;
    Skybox skybox;
    std::vector<RenderObject> objects;
    bool pressed[256]{};

    DemoScene(ID3D11Device* device, ID3D11DeviceContext* context, UINT width, UINT height)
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
          terrainTechnique(device, context, terrainShader, terrainShadowShader),
          regularTechnique(device, context, defaultShader, shadowShader),
          ground{terrainTechnique, moss, mossNormal, &displacement, &terrainNormal},
          brick{regularTechnique, bricks, bricksNormal},
          glass{regularTechnique, bricks, bricksNormal, nullptr, nullptr, {0.4f, 2, 4, 0.42f}},
          terrain(device, context, L"plane.obj", D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST),
          tower(device, context, L"unt.obj"),
          skybox(device, context, L"skybox.dds") {
        secondary.SetTransform({5, 4, 4}, {-5, -4, -4});
        dirLight.SetDirection({0.65f, -0.65f, -0.8f});
        dirLight.SetColor({1.0f, 0.98f, 0.92f}, {0.08f, 0.08f, 0.08f}, {0.1f, 0.1f, 0.1f});
        pointLight.SetPosition({2.6f, 2.5f, -0.75f});
        pointLight.SetColor({2.0f, 1.8f, 1.6f}, {0.08f, 0.08f, 0.08f}, {0.8f, 0.8f, 0.8f});
        pointLight.SetAttenuationCoefficients(0.3f, 0.18f);

        objects.emplace_back(terrain, ground, XMMatrixIdentity());
        objects.emplace_back(tower, brick, XMMatrixRotationY(-0.25f));
        for (int i = 0; i < 24; ++i) {
            const float angle = XM_2PI * i / 24;
            const auto transform = XMMatrixScaling(0.18f, 0.65f, 0.18f)
                * XMMatrixTranslation(3.6f * std::cos(angle), -0.5f, 3.6f * std::sin(angle));
            objects.emplace_back(tower, brick, transform, i != 0);
        }
        objects.emplace_back(tower, glass, XMMatrixScaling(0.5f, 1, 0.5f)
                             * XMMatrixTranslation(-1.7f, 0, -0.5f), false);
    }

    FrameData Frame(float dt) {
        time += dt;
        const auto rotation = XMMatrixRotationY(XMConvertToRadians(time * 15));
        XMStoreFloat4x4(&objects.front().world, rotation * XMMatrixScaling(1, 1, 1.25f));
        return {objects, dirLight, pointLight, camera, secondary, skybox, time, dt};
    }

    bool Toggle(int key, bool& value) {
        const bool down = Input::GetKey(key);
        const bool changed = down && !pressed[key];
        pressed[key] = down;
        if (changed) value = !value;
        return changed;
    }
};
