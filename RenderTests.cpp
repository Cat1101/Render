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

    void SaveFrame(Pixels pixels, int width, int height) {
        for (auto& pixel : pixels) {
            auto* rgba = reinterpret_cast<unsigned char*>(&pixel);
            std::swap(rgba[0], rgba[2]);
        }
        BITMAPFILEHEADER header{0x4d42, DWORD(54 + pixels.size() * 4), 0, 0, 54};
        BITMAPINFOHEADER info{40, width, -height, 1, 32, BI_RGB};
        std::ofstream file("multipass.bmp", std::ios::binary);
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
                puts(message->pDescription);
                ++warnings;
            }
        }
        Require(!warnings, "D3D11 warnings or errors");
        puts("D3D11 warnings/errors: 0");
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
        check(options.shadows, "shadows");
        check(options.sky, "sky");
        check(options.transparency, "transparency");
        check(options.preview, "second view");
        check(options.toneMap, "tone map");
        check(options.debugDepth, "depth overlay");
        check(scene.objects[1].castsShadow, "per-object shadow casting");
        check(scene.objects[1].receivesShadow, "per-object shadow reception");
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
