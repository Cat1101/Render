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

    void Exercise(GraphicsDevice& graphics) {
        ForwardRenderer renderer(graphics);
        DemoScene scene(graphics.GetDevice(), graphics.GetContext(), 1024, 576);
        RenderQueue queue;
        queue.Build(scene.objects);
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
        const auto lit = draw();
        SaveFrame(lit, 1024, 576, "pbr.bmp");
        options.direct = false;
        const auto indirect = draw();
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
        scene.camera.SetAspectRatio(480.0f / 720);
        Require(draw().size() == 480 * 720, "Resize");
        options.msaa = true;
        renderer.Resize();
        Require(renderer.SampleCount() == originalSamples, "Restore MSAA");
        draw();
    }
}

int main() {
    try {
        CheckLayout(L"hs.hlsl", "PShader", "ps_5_0", "FrameCB", 0, sizeof(FrameCB));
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
