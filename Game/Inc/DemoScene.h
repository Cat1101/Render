#pragma once
#include <cmath>
#include <algorithm>
#include "Render/Inc/ForwardRenderer.h"
#include "Game/Inc/FirstPlayerController.h"

struct DemoScene {
    Camera secondary{512, 288, 60, 0.1f, 300};
    Camera gridCamera;
    Camera camera;
    FirstPlayerController player;
    DirectionLight dirLight;
    PointLight pointLight;
    std::array<SpotLight, 2> headlights;
    DirectionLight gridSun;
    PointLight gridPoint;
    bool grid = false;
    bool manyLights = false;
    std::vector<PointLightShaderData> extraPoints;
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
    Mesh terrain, tower, sphere;
    std::vector<Material> swatches;
    std::vector<RenderObject> spheres;
    Skybox skybox;
    std::vector<RenderObject> objects;
    bool pressed[256]{};

    DemoScene(ID3D11Device* device, ID3D11DeviceContext* context, UINT width, UINT height)
        : gridCamera(width, height, 12, 0.1f, 10000),
          camera(width, height, 59.0f, 0.1f, 300.0f),
          player(&camera, {0.0f, 3.1f, -5.5f}, {0.0f, -0.50f, 1.0f}),
          terrainShader(device, context, L"hs.hlsl", "VShader", "PShader", "HShader", "DShader"),
          defaultShader(device, context, L"shaders1.hlsl", "VShader", "PShader"),
          terrainShadowShader(device, context, L"ShadowTesselation.hlsl",
                              "VShader", nullptr, "HShader", "DShader"),
          shadowShader(device, context, L"shadow_render.hlsl", "VShader", nullptr),
          moss(device, context, "moss_a.jpg", 0, Texture::Usage::BaseColor),
          mossNormal(device, context, "moss_n.jpg", 1),
          bricks(device, context, "bricks_diff.jpg", 0, Texture::Usage::BaseColor),
          bricksNormal(device, context, "bricks_n.jpg", 1),
          displacement(device, context, "heightmap.png", 0, Texture::Usage::TerrainMap),
          terrainNormal(device, context, "normalmap.PNG", 1, Texture::Usage::TerrainMap),
          terrainTechnique(device, context, terrainShader, terrainShadowShader),
          regularTechnique(device, context, defaultShader, shadowShader),
          ground{terrainTechnique, &moss, &mossNormal, &displacement, &terrainNormal},
          brick{regularTechnique, &bricks, &bricksNormal},
          glass{regularTechnique},
          terrain(device, L"plane.obj", D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST),
          tower(device, L"unt.obj"),
          sphere(Mesh::Sphere(device)),
          skybox(device, context, L"skybox.dds") {
        secondary.SetTransform({5, 4, 4}, {-5, -4, -4});
        dirLight.SetDirection({0.65f, -0.65f, -0.8f});
        dirLight.SetColor({1.0f, 0.98f, 0.92f}, 3.2f);
        pointLight.SetPosition({2.6f, 2.5f, -0.75f});
        pointLight.SetColor({1.0f, 0.9f, 0.8f}, 14);
        pointLight.SetRange(12);
        for (int i = 0; i < 2; ++i) {
            const float x = i == 0 ? -1.5f : 1.5f;
            headlights[i].SetTransform({x, 0.85f, -4}, {-x * 0.18f, -0.25f, 1});
            headlights[i].SetCone(9, 18, 9);
            headlights[i].SetColor({0.78f, 0.9f, 1}, 32);
        }

        // 497 points plus the primary point and two headlights.
        constexpr XMFLOAT3 colors[] = {{1, 0.1f, 0.04f}, {0.03f, 0.3f, 1}, {0.12f, 1, 0.24f}};
        for (int i = 0; i < 497; ++i) {
            const float x = (i % 23 - 11) * 0.43f;
            const float z = (i / 23 - 10.5f) * 0.45f;
            const float y = 0.28f + 0.35f * std::sin(i * 1.4f);
            extraPoints.push_back({{x, y, z}, 1.25f, colors[(i / 4 + i / 92) % 3], 0.8f});
        }

        ground.properties.roughness = 0.86f;
        brick.properties.roughness = 0.67f;
        glass.properties.baseColor = {0.06f, 0.44f, 0.66f};
        glass.properties.opacity = 0.42f;
        glass.properties.roughness = 0.16f;
        gridSun.SetDirection({0.5f, -0.6f, 1});
        gridSun.SetColor({1, 0.97f, 0.92f}, 2.2f);
        gridPoint.SetPosition({-2, 4, -4});
        gridPoint.SetColor({1, 0.9f, 0.8f}, 12);
        swatches.reserve(15);
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 5; ++col) {
                auto& material = swatches.emplace_back(Material{regularTechnique});
                material.properties.baseColor = {0.87f, 0.38f, 0.12f};
                material.properties.metallic = 0.5f * row;
                material.properties.roughness = 0.1f + 0.2f * col;
                const auto transform = XMMatrixTranslation(2.4f * (col - 2), 2.4f * (1 - row), 0);
                spheres.emplace_back(sphere, material, transform);
            }
        }
        Resize(width, height);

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

    void Resize(UINT width, UINT height) {
        camera.SetViewport(width, height);
        gridCamera.SetViewport(width, height);
        const float aspect = float(width) / height;
        const float distance = (std::max)(36.0f, 60.0f / aspect);
        gridCamera.SetTransform({0, 0, -distance}, {0, 0, 1});
    }

    void SetGrid(bool enabled) {
        if (enabled == grid) return;
        if (enabled) skybox.Environment().UseStudio();
        else skybox.Environment().LoadDDS(L"skybox.dds");
        grid = enabled;
    }

    FrameData Frame(float dt) {
        time += dt;
        if (grid) {
            return {spheres, gridSun, gridPoint, {}, gridCamera, secondary, skybox, time, dt};
        }
        const auto rotation = XMMatrixRotationY(XMConvertToRadians(time * 15));
        objects.front().SetWorld(rotation * XMMatrixScaling(1, 1, 1.25f));
        return {objects, dirLight, pointLight, headlights, camera, secondary, skybox, time, dt,
                manyLights ? std::span<const PointLightShaderData>(extraPoints) : std::span<const PointLightShaderData>{}};
    }

    bool Toggle(int key, bool& value) {
        const bool down = Input::GetKey(key);
        const bool changed = down && !pressed[key];
        pressed[key] = down;
        if (changed) value = !value;
        return changed;
    }
};
