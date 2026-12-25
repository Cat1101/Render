#include "Game/Inc/DemoScene.h"
#include <d3d11sdklayers.h>
#include <cstdio>
#include <fstream>
#include <algorithm>

namespace {
    using Pixels = std::vector<unsigned>;

    void Require(bool ok, const char* message) {
        if (!ok) throw std::runtime_error(message);
    }

    void CheckLayout(LPCWSTR path, const char* entry, const char* profile,
                     const char* name, UINT slot, UINT size) {
        ComPtr<ID3DBlob> code;
        ThrowIfFailed(D3DCompileFromFile(path, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
                                          entry, profile, D3DCOMPILE_WARNINGS_ARE_ERRORS, 0,
                                          code.GetAddressOf(), nullptr), "Compile layout probe");
        ComPtr<ID3D11ShaderReflection> reflection;
        ThrowIfFailed(D3DReflect(code->GetBufferPointer(), code->GetBufferSize(),
                                 IID_PPV_ARGS(reflection.GetAddressOf())), "Reflect");
        D3D11_SHADER_BUFFER_DESC buffer{};
        D3D11_SHADER_INPUT_BIND_DESC binding{};
        ThrowIfFailed(reflection->GetConstantBufferByName(name)->GetDesc(&buffer), name);
        ThrowIfFailed(reflection->GetResourceBindingDescByName(name, &binding), name);
        Require(buffer.Size == size && binding.BindPoint == slot, name);
    }

    Pixels ReadBack(GraphicsDevice& graphics) {
        ComPtr<ID3D11Resource> source;
        graphics.GetBackBuffer()->GetResource(source.GetAddressOf());
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = graphics.GetWidth();
        desc.Height = graphics.GetHeight();
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.ArraySize = desc.MipLevels = desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_STAGING;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> staging;
        ThrowIfFailed(graphics.GetDevice()->CreateTexture2D(&desc, nullptr, staging.GetAddressOf()), "Readback");
        auto* gpu = graphics.GetContext();
        gpu->CopyResource(staging.Get(), source.Get());
        Pixels pixels(desc.Width * desc.Height);
        D3D11_MAPPED_SUBRESOURCE data;
        ThrowIfFailed(gpu->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &data), "Map");
        for (UINT y = 0; y < desc.Height; ++y) {
            std::memcpy(pixels.data() + y * desc.Width,
                        static_cast<char*>(data.pData) + y * data.RowPitch, desc.Width * 4);
        }
        gpu->Unmap(staging.Get(), 0);
        return pixels;
    }

    size_t ChangedPixels(const Pixels& a, const Pixels& b) {
        Require(a.size() == b.size(), "Frame sizes differ");
        size_t count = 0;
        for (size_t i = 0; i < a.size(); ++i) {
            // Allow one quantization step per channel on independent GPU draws.
            for (int shift : {0, 8, 16}) {
                int first = (a[i] >> shift) & 255;
                int second = (b[i] >> shift) & 255;
                if (std::abs(first - second) > 1) {
                    ++count;
                    break;
                }
            }
        }
        return count;
    }

    void SaveFrame(Pixels pixels, int width, int height, const char* name = "multipass.bmp") {
        for (auto& pixel : pixels) {
            auto* rgba = reinterpret_cast<unsigned char*>(&pixel);
            std::swap(rgba[0], rgba[2]);
        }
        BITMAPFILEHEADER header{0x4d42, DWORD(54 + pixels.size() * 4), 0, 0, 54};
        BITMAPINFOHEADER info{40, width, -height, 1, 32, BI_RGB};
        std::ofstream file(name, std::ios::binary);
        file.write(reinterpret_cast<char*>(&header), sizeof(header));
        file.write(reinterpret_cast<char*>(&info), sizeof(info));
        file.write(reinterpret_cast<char*>(pixels.data()), pixels.size() * 4);
        Require(file.good(), "Cannot write test frame");
    }

    void CheckMessages(ID3D11InfoQueue* queue) {
        if (!queue) {
            puts("Debug layer absent, checking images only");
            return;
        }
        unsigned warnings = 0;
        for (UINT64 i = 0; i < queue->GetNumStoredMessages(); ++i) {
            SIZE_T size = 0;
            queue->GetMessage(i, nullptr, &size);
            std::vector<char> bytes(size);
            auto* message = reinterpret_cast<D3D11_MESSAGE*>(bytes.data());
            ThrowIfFailed(queue->GetMessage(i, message, &size), "GetMessage");
            if (message->Severity <= D3D11_MESSAGE_SEVERITY_WARNING) {
                if (warnings < 10) puts(message->pDescription);
                ++warnings;
            }
        }
        Require(!warnings, "D3D11 warnings or errors");
        puts("D3D11 warnings/errors: 0");
    }

    Texture SolidMap(ID3D11Device* device, unsigned rgba) {
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = desc.Height = desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.Usage = D3D11_USAGE_IMMUTABLE;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{&rgba, 4};
        ComPtr<ID3D11Texture2D> texture;
        ComPtr<ID3D11ShaderResourceView> view;
        ThrowIfFailed(device->CreateTexture2D(&desc, &data, texture.GetAddressOf()), "Test map");
        ThrowIfFailed(device->CreateShaderResourceView(texture.Get(), nullptr, view.GetAddressOf()), "Test SRV");
        return Texture(device, nullptr, view.Get(), 0);
    }

    void WriteHdrProbe() {
        // Six 1x1 faces in legacy DDS format D3DFMT_A32B32G32R32F.
        std::array<unsigned, 32> header{};
        header[0] = 0x20534444;
        header[1] = 124;
        header[2] = 0x100f;
        header[3] = header[4] = 1;
        header[5] = 16;
        header[19] = 32;
        header[20] = 4;
        header[21] = 116;
        header[27] = 0x1008;
        header[28] = 0xfe00;
        std::ofstream file("test-hdr.dds", std::ios::binary);
        file.write(reinterpret_cast<char*>(header.data()), sizeof(header));
        const float color[] = {4, 0.1f, 0.05f, 1};
        for (int face = 0; face < 6; ++face)
            file.write(reinterpret_cast<const char*>(color), sizeof(color));
        Require(file.good(), "Write HDR probe");
    }

    void CheckBounds(const DemoScene& scene) {
        Camera camera(512, 512, 90, 1, 10);
        camera.SetTransform({0, 0, 0}, {0, 0, 1});
        const FrustumCuller volume(camera.View().frustum);
        Require(volume.Intersects({{0, 0, 0.5f}, {1, 1, 0.5f}}), "Near plane contact");
        Require(volume.Intersects({{0, 0, 11}, {1, 1, 1}}), "Far plane contact");
        Require(volume.Intersects({{6, 0, 5}, {1, 1, 0}}), "Side plane contact");
        Require(!volume.Intersects({{7, 0, 5}, {1, 1, 0}}), "Outside side plane");
        Require(!volume.Intersects({{0, 0, -5}, {1, 1, 1}}), "Behind eye");
        camera.SetViewport(1024, 512);
        Require(FrustumCuller(camera.View().frustum).Intersects({{7, 0, 5}, {1, 1, 0}}), "Aspect update");
        camera.SetTransform({10, 0, 0}, {0, 1, 0});
        Require(FrustumCuller(camera.View().frustum).Intersects({{10, 5, 0}, {1, 1, 1}}), "Vertical view");
        const auto& view = camera.View();
        const auto identity = XMLoadFloat4x4(&view.viewProjection) * XMLoadFloat4x4(&view.inverseViewProjection);
        for (int i = 0; i < 4; ++i)
            Require(XMVector4NearEqual(identity.r[i], XMMatrixIdentity().r[i], XMVectorReplicate(0.0001f)),
                    "View projection inverse");

        RenderObject sphere(scene.sphere, scene.brick, XMMatrixIdentity());
        Require(std::abs(sphere.WorldSphere().Radius - 1) < 0.001f, "Local sphere");
        sphere.SetWorld(XMMatrixScaling(2, 3, 4) * XMMatrixRotationY(XM_PIDIV2) * XMMatrixTranslation(5, 6, 7));
        const auto& box = sphere.WorldBox();
        Require(std::abs(box.Extents.x - 4) < 0.001f && std::abs(box.Extents.z - 2) < 0.001f &&
                box.Center.y == 6 && sphere.WorldSphere().Radius >= 3.999f, "World bounds");
        const auto model = XMMatrixScaling(2, 0.1f, 4) * XMMatrixRotationZ(0.5f);
        RenderObject ground(scene.terrain, scene.ground, model);
        BoundingBox base;
        scene.terrain.LocalBox().Transform(base, model);
        const auto& displaced = ground.WorldBox();
        Require(std::abs(displaced.Center.y - base.Center.y + 0.25f) < 0.0001f &&
                std::abs(displaced.Extents.y - base.Extents.y - 0.75f) < 0.0001f, "World Y displacement");

        RenderQueue queue;
        PassStats shadow;
        std::array<RenderObject, 2> casters = {
            RenderObject(scene.sphere, scene.brick, XMMatrixTranslation(0, 0, 5)),
            RenderObject(scene.sphere, scene.brick, XMMatrixTranslation(9, 0, 9))
        };
        XMFLOAT4X4 ortho;
        XMStoreFloat4x4(&ortho, XMMatrixOrthographicLH(10, 10, 1, 15));
        queue.BuildCasters(casters, ortho, shadow, true);
        Require(queue.casters.size() == 1 && queue.casters.front() == &casters[0], "Sun volume");
        PointLight point;
        point.SetPosition({});
        point.SetRange(10);
        const auto front = point.GetShadowMatrices()[4];
        queue.BuildCasters(casters, front, shadow, true);
        Require(queue.casters.size() == 2, "Cube seam");
        const BoundingSphere range({}, 10);
        queue.BuildCasters(casters, front, shadow, true, &range);
        Require(queue.casters.size() == 1 && queue.casters.front() == &casters[0], "Point range");

        ViewStats stats;
        std::array<RenderObject, 2> glass = {
            RenderObject(scene.sphere, scene.glass, XMMatrixTranslation(0, 0, 2)),
            RenderObject(scene.sphere, scene.glass, XMMatrixTranslation(0, 0, 6))
        };
        camera.SetTransform({}, {0, 0, 1});
        queue.BuildView(glass, camera.View(), stats, true, true);
        Require(queue.transparent.size() == 2 && queue.transparent.front() == &glass[1], "Alpha ordering");
        camera.SetTransform({0, 0, 8}, {0, 0, -1});
        queue.BuildView(glass, camera.View(), stats, true, true);
        Require(queue.transparent.size() == 2 && queue.transparent.front() == &glass[0], "Reverse alpha order");
    }

    void CheckDepthViews(GraphicsDevice& graphics, UINT samples) {
        DepthBuffer depth(graphics.GetDevice(), 128, 128, DepthBuffer::Type::Scene, samples);
        D3D11_SHADER_RESOURCE_VIEW_DESC srv{};
        depth.SRV()->GetDesc(&srv);
        Require(srv.Format == DXGI_FORMAT_R32_FLOAT && srv.ViewDimension ==
                (samples == 1 ? D3D11_SRV_DIMENSION_TEXTURE2D : D3D11_SRV_DIMENSION_TEXTURE2DMS),
                "Depth SRV format");
        D3D11_DEPTH_STENCIL_VIEW_DESC dsv{};
        depth.ReadOnlyDSV()->GetDesc(&dsv);
        Require(dsv.Flags == D3D11_DSV_READ_ONLY_DEPTH && dsv.Format == DXGI_FORMAT_D32_FLOAT,
                "Read-only DSV");
        auto* gpu = graphics.GetContext();
        auto* view = depth.SRV();
        gpu->OMSetRenderTargets(0, nullptr, depth.ReadOnlyDSV());
        gpu->PSSetShaderResources(0, 1, &view);
        ComPtr<ID3D11ShaderResourceView> bound;
        gpu->PSGetShaderResources(0, 1, bound.GetAddressOf());
        Require(bound.Get() == view, "Depth SRV and read-only DSV conflict");
        view = nullptr;
        gpu->PSSetShaderResources(0, 1, &view);
        gpu->OMSetRenderTargets(0, nullptr, nullptr);
    }

    void CheckPrepass(GraphicsDevice& graphics, ForwardRenderer& renderer, DemoScene& scene,
                      const char* label, bool benchmark = false, bool save = false) {
        auto* gpu = graphics.GetContext();
        ComPtr<ID3D11Query> query;
        const D3D11_QUERY_DESC desc{D3D11_QUERY_PIPELINE_STATISTICS};
        ThrowIfFailed(graphics.GetDevice()->CreateQuery(&desc, query.GetAddressOf()), "Pipeline query");
        std::array<std::vector<double>, 2> times;
        UINT64 invocations[2]{};
        unsigned calls[2]{};
        Pixels reference;
        const auto previous = renderer.options.depthPrePass;
        auto last = renderer.LatestGpuTime().frame;
        const int rounds = benchmark ? 13 : 1;
        for (int i = 0; i < rounds; ++i) {
            for (int mode : {0, 1}) {
                renderer.options.depthPrePass = mode != 0;
                if (!i) gpu->Begin(query.Get());
                renderer.Render(scene.Frame(0));
                if (!i) gpu->End(query.Get());
                auto pixels = ReadBack(graphics);
                graphics.Present(false);
                const auto timing = renderer.LatestGpuTime();
                if (i >= 2 && timing.frame > last && timing.prepass == bool(mode))
                    times[mode].push_back(timing.milliseconds);
                last = timing.frame;
                if (i) continue;
                D3D11_QUERY_DATA_PIPELINE_STATISTICS data{};
                Require(gpu->GetData(query.Get(), &data, sizeof(data), 0) == S_OK, "Pipeline query pending");
                invocations[mode] = data.PSInvocations;
                const auto& stats = renderer.Stats();
                calls[mode] = stats.Total().drawCalls;
                for (const auto* view : {&stats.main, &stats.secondary}) {
                    Require(view->depth.drawCalls == (mode ? view->opaque.drawCalls : 0) &&
                            view->depth.patches == (mode ? view->opaque.patches : 0),
                            "Depth pass must reuse visible opaque geometry");
                }
                if (save) SaveFrame(pixels, graphics.GetWidth(), graphics.GetHeight(),
                                    mode ? "depth-on.bmp" : "depth-off.bmp");
                if (!mode) reference = std::move(pixels);
                else {
                    const auto changed = ChangedPixels(reference, pixels);
                    printf("Prepass %s: changed=%zu draws=%u->%u PS=%llu->%llu\n",
                           label, changed, calls[0], calls[1], invocations[0], invocations[1]);
                    Require(changed == 0, "Depth prepass changed image");
                }
            }
        }
        renderer.options.depthPrePass = previous;
        if (!benchmark) return;
        for (auto& samples : times) {
            Require(samples.size() >= 5, "Insufficient valid timestamp pairs");
            std::sort(samples.begin(), samples.end());
        }
        printf("%s GPU median (ms): %.3f -> %.3f\n", label,
               times[0][times[0].size() / 2], times[1][times[1].size() / 2]);
    }

    void InspectTiles(GraphicsDevice& graphics, const LightGrid& grid, bool overflow) {
        ComPtr<ID3D11Resource> source;
        grid.tiles.SRV()->GetResource(source.GetAddressOf());
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth = grid.columns * grid.rows * sizeof(TileData);
        desc.Usage = D3D11_USAGE_STAGING;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Buffer> copy;
        ThrowIfFailed(graphics.GetDevice()->CreateBuffer(&desc, nullptr, copy.GetAddressOf()), "Grid staging");
        auto* gpu = graphics.GetContext();
        gpu->CopyResource(copy.Get(), source.Get());
        D3D11_MAPPED_SUBRESOURCE mapped;
        ThrowIfFailed(gpu->Map(copy.Get(), 0, D3D11_MAP_READ, 0, &mapped), "Read light grid");
        const auto* tiles = static_cast<const TileData*>(mapped.pData);
        unsigned peak = 0, empty = 0, full = 0;
        bool offsets = true;
        for (UINT i = 0; i < grid.columns * grid.rows; ++i) {
            offsets &= tiles[i].offset == i * LightGrid::MaxLights;
            peak = (std::max)(peak, tiles[i].count);
            empty += tiles[i].count == 0;
            full += tiles[i].count > LightGrid::MaxLights;
        }
        gpu->Unmap(copy.Get(), 0);
        printf("Grid %ux%u: empty=%u peak=%u overflow=%u\n", grid.columns, grid.rows, empty, peak, full);
        Require(offsets && peak > 3 && empty && (full > 0) == overflow, "Invalid light grid");
    }

    void CheckForwardPlus(GraphicsDevice& graphics, ForwardRenderer& renderer, DemoScene& scene,
                          FrameData frame, const char* label, bool benchmark = false) {
        auto& options = renderer.options;
        const bool previous = options.forwardPlus;
        std::array<std::vector<double>, 2> lighting, total;
        Pixels reference;
        auto last = renderer.LatestGpuTime().frame;
        for (int i = 0; i < (benchmark ? 13 : 1); ++i) {
            for (int mode : {0, 1}) {
                options.forwardPlus = mode != 0;
                renderer.Render(frame);
                auto pixels = ReadBack(graphics);
                graphics.Present(false);
                const auto timing = renderer.LatestGpuTime();
                const bool tiled = mode && options.depthPrePass;
                if (i >= 2 && timing.frame > last && timing.tiled == tiled) {
                    lighting[mode].push_back(timing.lightingMs);
                    total[mode].push_back(timing.milliseconds);
                }
                last = timing.frame;
                if (i) continue;
                const auto& stats = renderer.Stats();
                Require(stats.main.tilesX == (tiled ? (graphics.GetWidth() + 15) / 16 : 0) &&
                        stats.main.tilesY == (tiled ? (graphics.GetHeight() + 15) / 16 : 0) &&
                        stats.secondary.tilesX == (tiled && options.preview ? 32 : 0), "Per-view dispatch");
                if (benchmark)
                    SaveFrame(pixels, graphics.GetWidth(), graphics.GetHeight(),
                              mode ? "forward-plus.bmp" : "forward.bmp");
                if (!mode) reference = std::move(pixels);
                else {
                    auto changed = ChangedPixels(reference, pixels);
                    printf("Forward+ %s: lights=%u changed=%zu\n", label, stats.localLights, changed);
                    Require(changed == 0, "Forward+ differs from Forward");
                }
            }
        }
        options.forwardPlus = previous;
        if (!benchmark) return;
        const auto median = [](std::vector<double>& values) {
            Require(values.size() >= 5, "Missing Forward+ timestamps");
            std::sort(values.begin(), values.end());
            return values[values.size() / 2];
        };
        printf("GPU ms: opaque incl. cull %.3f -> %.3f, frame %.3f -> %.3f\n",
               median(lighting[0]), median(lighting[1]), median(total[0]), median(total[1]));
        InspectTiles(graphics, renderer.MainGrid(), false);
        scene.manyLights = false;
        renderer.Render(scene.Frame(0));
        Require(ChangedPixels(reference, ReadBack(graphics)) > 10000, "Extra lights have no effect");
        graphics.Present(false);
        scene.manyLights = true;
    }


    void Exercise(GraphicsDevice& graphics) {
        ForwardRenderer renderer(graphics);
        DemoScene scene(graphics.GetDevice(), graphics.GetContext(), 1024, 576);
        CheckBounds(scene);
        RenderQueue queue;
        ViewStats viewStats;
        PassStats shadowStats;
        queue.BuildView(scene.objects, scene.camera.View(), viewStats, false, true);
        queue.BuildCasters(scene.objects, scene.dirLight.GetViewProjectionMatrix(), shadowStats, false);
        Require(queue.opaque.size() == 26 && queue.casters.size() == 25 &&
                queue.transparent.size() == 1, "Queue membership");
        const auto draw = [&]() {
            renderer.Render(scene.Frame(0));
            auto pixels = ReadBack(graphics);
            graphics.Present(false);
            return pixels;
        };
        graphics.Resize(1024, 576);
        renderer.Resize();
        auto& options = renderer.options;
        printf("Scene samples: %u\n", renderer.SampleCount());
        const auto compare = [&](const char* label) {
            options.culling = false;
            const auto reference = draw();
            const auto before = renderer.Stats();
            options.culling = true;
            const auto result = draw();
            const auto& after = renderer.Stats();
            const auto changed = ChangedPixels(reference, result);
            printf("%s: changed=%zu draws=%u->%u triangles=%llu->%llu patches=%llu->%llu "
                   "main=%u/%u secondary=%u/%u sun=%u/%u cube=",
                   label, changed, before.Total().drawCalls, after.Total().drawCalls,
                   before.Total().triangles, after.Total().triangles,
                   before.Total().patches, after.Total().patches,
                   after.main.Total().visible, after.main.Total().objects,
                   after.secondary.Total().visible, after.secondary.Total().objects,
                   after.sun.visible, after.sun.objects);
            for (const auto& face : after.cube) printf(" %u", face.visible);
            puts("");
            Require(changed < 10, label);
            Require(after.Total().drawCalls + after.Total().culled + after.main.depth.culled +
                    after.secondary.depth.culled == before.Total().drawCalls,
                    "Draw accounting");
            return result;
        };
        CheckDepthViews(graphics, renderer.SampleCount());
        CheckDepthViews(graphics, 1);
        scene.manyLights = true;
        CheckForwardPlus(graphics, renderer, scene, scene.Frame(0), "500 lights", true);
        Require(renderer.MainGrid().columns == 64, "Grid width");
        options.preview = true;
        CheckForwardPlus(graphics, renderer, scene, scene.Frame(0), "two views");
        options.preview = false;
        options.depthPrePass = false;
        CheckForwardPlus(graphics, renderer, scene, scene.Frame(0), "no prepass");
        options.depthPrePass = true;
        std::vector<PointLightShaderData> dense(150, {{0, 2, 0}, 16, {0.1f, 0.3f, 1}, 0.01f});
        auto crowded = scene.Frame(0);
        crowded.extraPoints = dense;
        CheckForwardPlus(graphics, renderer, scene, crowded, "overflow");
        InspectTiles(graphics, renderer.MainGrid(), true);
        scene.manyLights = false;
        std::vector<SpotLight> cones(10, scene.headlights[0]);
        auto beams = scene.Frame(0);
        beams.spots = cones;
        CheckForwardPlus(graphics, renderer, scene, beams, "10 spots");
        options.direct = false;
        CheckForwardPlus(graphics, renderer, scene, scene.Frame(0), "no lights");
        options.direct = true;
        CheckPrepass(graphics, renderer, scene, "terrain", true, true);
        compare("base");
        options.preview = true;
        const auto initial = scene.camera;
        scene.camera.SetTransform({1, 1, -2}, {1, -0.3f, 0.3f});
        options.culling = false;
        CheckPrepass(graphics, renderer, scene, "two views, no culling");
        SaveFrame(draw(), 1024, 576, "before.bmp");
        SaveFrame(compare("turned"), 1024, 576, "after.bmp");
        const auto& stats = renderer.Stats();
        Require(stats.main.Total().culled > 0 && stats.main.Total().visible != stats.secondary.Total().visible &&
                stats.Total().patches > 0, "Independent visibility and terrain");
        scene.camera = initial;
        options.preview = false;
        scene.time = 2.5f;
        CheckPrepass(graphics, renderer, scene, "rotated terrain");
        compare("rotated terrain");
        scene.time = 0;
        const auto originalObjects = scene.objects;
        const auto originalSun = scene.dirLight;
        scene.objects.erase(scene.objects.begin() + 1, scene.objects.end());
        scene.objects.emplace_back(scene.sphere, scene.brick, XMMatrixTranslation(0, 5, 0));
        scene.dirLight.SetDirection({0, -1, 0});
        const auto shadow = compare("offscreen caster");
        Require(stats.main.Total().visible == 1 && stats.sun.visible == 2, "Offscreen shadow queue");
        scene.objects.back().castsShadow = false;
        const auto noCaster = draw();
        printf("Offscreen shadow changed %zu pixels\n", ChangedPixels(shadow, noCaster));
        Require(ChangedPixels(shadow, noCaster) > 100, "Missing offscreen shadow");
        SaveFrame(shadow, 1024, 576, "caster.bmp");
        SaveFrame(noCaster, 1024, 576, "no-caster.bmp");
        scene.objects = originalObjects;
        scene.dirLight = originalSun;
        // Same material preserves far-to-near order under the stable material sort.
        scene.objects.front().visible = false;
        scene.objects.erase(scene.objects.begin() + 1, scene.objects.end());
        scene.camera.SetTransform({0, 0, -3}, {0, 0, 1});
        for (int layer = 11; layer >= 0; --layer) {
            const float scale = 1.2f + layer * 0.1f;
            scene.objects.emplace_back(scene.sphere, scene.brick,
                XMMatrixScaling(scale, scale, scale) * XMMatrixTranslation(0, 0, layer * 0.32f), false);
        }
        options.shadows = false;
        CheckPrepass(graphics, renderer, scene, "overdraw", true);
        // Two materials at identical depth must pick the same winner with LESS and EQUAL.
        scene.objects.erase(scene.objects.begin() + 1, scene.objects.end());
        scene.objects.emplace_back(scene.sphere, scene.brick, XMMatrixIdentity(), false);
        scene.objects.emplace_back(scene.sphere, scene.swatches.front(), XMMatrixIdentity(), false);
        CheckPrepass(graphics, renderer, scene, "coplanar materials");
        options.shadows = true;
        scene.camera = initial;
        scene.objects = originalObjects;
        const auto baseline = draw();
        Require(ChangedPixels(baseline, draw()) < 10, "Unstable frame");
        const auto check = [&](bool& flag, const char* name) {
            flag = !flag;
            auto changed = draw();
            flag = !flag;
            const auto count = ChangedPixels(baseline, changed);
            printf("%s changed %zu pixels\n", name, count);
            Require(count > 50, name);
        };
        check(options.ibl, "IBL");
        check(options.direct, "direct light");
        check(options.headlights, "spotlights");
        check(options.shadows, "shadows");
        check(options.sky, "sky");
        check(options.transparency, "transparency");
        check(options.preview, "second view");
        check(options.toneMap, "tone map");
        check(options.debugDepth, "depth overlay");
        check(scene.objects[1].castsShadow, "per-object shadow casting");
        check(scene.objects[1].receivesShadow, "per-object shadow reception");
        auto& environment = scene.skybox.Environment();
        auto* lut = environment.Lut();
        D3D11_SHADER_RESOURCE_VIEW_DESC format{};
        environment.Source()->GetDesc(&format);
        Require(format.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB, "LDR sky must decode sRGB");
        scene.SetGrid(true);
        environment.Source()->GetDesc(&format);
        Require(format.Format == DXGI_FORMAT_R16G16B16A16_FLOAT && environment.Lut() == lut,
                "HDR source or LUT lifetime");
        options.sky = false;
        const auto lit = compare("PBR");
        SaveFrame(lit, 1024, 576, "pbr.bmp");
        options.direct = false;
        CheckPrepass(graphics, renderer, scene, "IBL", true);
        const auto indirect = compare("IBL");
        SaveFrame(indirect, 1024, 576, "ibl.bmp");
        options.ibl = false;
        const auto dark = draw();
        Require(ChangedPixels(lit, indirect) > 500, "Direct PBR contribution");
        Require(ChangedPixels(indirect, dark) > 50000, "IBL contribution");
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 5; ++col) {
                const int center = (288 + (row - 1) * 183) * 1024 + 512 + (col - 2) * 183;
                Require((dark[center] & 0xffffff) == 0, "Light leak");
                Require((indirect[center] & 0xffffff) != 0, "Missing IBL on sphere");
            }
        }
        options.ibl = true;
        for (auto& sample : scene.swatches) sample.properties.roughness = 0.5f;
        const auto sameRoughness = draw();
        Require(ChangedPixels(indirect, sameRoughness) > 5000, "Roughness response");
        for (auto& sample : scene.swatches) sample.properties.metallic = 0;
        Require(ChangedPixels(sameRoughness, draw()) > 5000, "Metallic response");
        auto& sample = scene.swatches[7];
        auto packed = SolidMap(graphics.GetDevice(), 0xffc04080);
        auto red = SolidMap(graphics.GetDevice(), 0xff000080);
        auto green = SolidMap(graphics.GetDevice(), 0xff000040);
        auto blue = SolidMap(graphics.GetDevice(), 0xff0000c0);
        const auto plain = draw();
        sample.orm = &packed;
        const auto combined = draw();
        Require(ChangedPixels(plain, combined) > 500, "ORM not sampled");
        sample.orm = nullptr;
        sample.ao = &red;
        sample.roughness = &green;
        sample.metallic = &blue;
        Require(ChangedPixels(combined, draw()) < 10, "ORM channel order");
        sample.opacity = &red;
        Require(ChangedPixels(combined, draw()) > 500, "Opacity map");
        sample.opacity = nullptr;
        sample.normal = &scene.bricksNormal;
        sample.properties.normalStrength = 0;
        Require(ChangedPixels(combined, draw()) < 10, "Normal strength zero");
        sample.properties.normalStrength = 1;
        Require(ChangedPixels(combined, draw()) > 500, "Normal map");
        Texture emission(graphics.GetDevice(), graphics.GetContext(), "bricks_diff.jpg", 3,
                         Texture::Usage::Emissive);
        emission.SRV()->GetDesc(&format);
        Require(format.Format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, "Emissive decoding");
        sample.emissive = &emission;
        options.ibl = false;
        sample.properties.emissiveStrength = 4;
        Require(ChangedPixels(dark, draw()) > 500, "Emission in darkness");
        sample.properties.emissiveStrength = 0;
        Require(ChangedPixels(dark, draw()) < 10, "Emission strength zero");
        options.ibl = true;
        WriteHdrProbe();
        environment.LoadDDS(L"test-hdr.dds");
        environment.Source()->GetDesc(&format);
        Require(format.Format == DXGI_FORMAT_R32G32B32A32_FLOAT, "Linear DDS probe");
        Require(ChangedPixels(plain, draw()) > 100000, "Environment did not change");
        scene.SetGrid(false);
        options.direct = options.sky = true;
        Require(environment.Lut() == lut, "BRDF LUT recreated");
        Require(ChangedPixels(baseline, draw()) < 10, "Environment restoration");
        options.preview = options.debugDepth = true;
        SaveFrame(draw(), 1024, 576);
        const auto originalSamples = renderer.SampleCount();
        options.msaa = false;
        renderer.Resize();
        Require(renderer.SampleCount() == 1, "Disable MSAA");
        draw();
        if (originalSamples > 1) {
            options.preview = options.debugDepth = false;
            Require(ChangedPixels(baseline, draw()) > 50, "MSAA has no effect");
            options.preview = options.debugDepth = true;
        }
        graphics.Resize(0, 0);
        Require(graphics.GetWidth() == 1024, "Minimize");
        graphics.Resize(480, 720);
        renderer.Resize();
        scene.Resize(480, 720);
        CheckPrepass(graphics, renderer, scene, "portrait 1x");
        graphics.Resize(487, 723);
        renderer.Resize();
        scene.Resize(487, 723);
        scene.manyLights = true;
        CheckForwardPlus(graphics, renderer, scene, scene.Frame(0), "partial tiles 1x");
        scene.manyLights = false;
        graphics.Resize(480, 720);
        renderer.Resize();
        scene.Resize(480, 720);
        Require(compare("portrait").size() == 480 * 720, "Resize");
        options.msaa = true;
        renderer.Resize();
        Require(renderer.SampleCount() == originalSamples, "Restore MSAA");
        draw();
    }
}

int main() {
    try {
        CheckLayout(L"hs.hlsl", "PShader", "ps_5_0", "FrameCB", 0, sizeof(FrameCB));
        CheckLayout(L"LightCulling.hlsl", "CullMS", "cs_5_0", "TileCB", 5, sizeof(TileCB));
        CheckLayout(L"ShadowTesselation.hlsl", "DShader", "ds_5_0", "ViewCB", 1, sizeof(ViewCB));
        CheckLayout(L"shaders1.hlsl", "VShader", "vs_5_0", "ObjectCB", 2, sizeof(ObjectCB));
        CheckLayout(L"shaders1.hlsl", "PShader", "ps_5_0", "MaterialCB", 3, sizeof(MaterialCB));
        CheckLayout(L"PostProcess.hlsl", "PS", "ps_5_0", "PassCB", 4, sizeof(PassCB));
        HWND window = CreateWindowExA(0, "STATIC", "Render tests", WS_OVERLAPPEDWINDOW,
                                      0, 0, 800, 600, nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
        Require(window != nullptr, "Test window");
        GraphicsDevice graphics;
        graphics.Initialize(window);
        ComPtr<ID3D11InfoQueue> queue;
        graphics.GetDevice()->QueryInterface(IID_PPV_ARGS(queue.GetAddressOf()));
        Exercise(graphics);
        graphics.Shutdown();
        DestroyWindow(window);
        CheckMessages(queue.Get());
        return 0;
    } catch (const std::exception& error) {
        puts(error.what());
        return 1;
    }
}
