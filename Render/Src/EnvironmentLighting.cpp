#include "Render/Inc/EnvironmentLighting.h"
#include "Render/Inc/ShaderProgram.h"
#include "DDSTextureLoader11.h"

EnvironmentLighting::EnvironmentLighting(ID3D11Device* device, ID3D11DeviceContext* context, LPCWSTR path)
    : device(device), gpu(context), params(device) {
    D3D11_SAMPLER_DESC desc{};
    desc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    desc.AddressU = desc.AddressV = desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    desc.MaxLOD = D3D11_FLOAT32_MAX;
    desc.MaxAnisotropy = 1;
    desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    ThrowIfFailed(device->CreateSamplerState(&desc, sampler.GetAddressOf()), "Environment sampler");

    const auto compile = [&](const char* entry, ID3D11ComputeShader** shader) {
        auto code = ShaderProgram::CompileShader(L"Environment.hlsl", entry, "cs_5_0");
        ThrowIfFailed(device->CreateComputeShader(code->GetBufferPointer(), code->GetBufferSize(),
                                                  nullptr, shader), entry);
    };
    compile("BakeCube", cubeShader.GetAddressOf());
    compile("BakeLut", lutShader.GetAddressOf());
    lut = Bake(Lookup, 256, 1);
    LoadDDS(path);
}

void EnvironmentLighting::LoadDDS(LPCWSTR path) {
    View next;
    // Force sRGB only affects formats with an sRGB variant. Float and BC6H remain linear.
    ThrowIfFailed(DirectX::CreateDDSTextureFromFileEx(device, path, 0, D3D11_USAGE_DEFAULT,
                  D3D11_BIND_SHADER_RESOURCE, 0, 0, DirectX::DDS_LOADER_FORCE_SRGB, nullptr,
                  next.GetAddressOf()), "Load DDS environment");
    D3D11_SHADER_RESOURCE_VIEW_DESC desc{};
    next->GetDesc(&desc);
    if (desc.ViewDimension != D3D11_SRV_DIMENSION_TEXTURECUBE)
        throw std::invalid_argument("Environment requires a single DDS cube");
    SetEnvironment(next);
}

void EnvironmentLighting::UseStudio() {
    SetEnvironment(Bake(Studio, 256, 9));
}

void EnvironmentLighting::SetEnvironment(View next) {
    auto diffuse = Bake(Diffuse, 32, 1, next.Get());
    auto specular = Bake(Specular, 128, 8, next.Get());
    source = next;
    irradiance = diffuse;
    prefiltered = specular;
}

EnvironmentLighting::View EnvironmentLighting::Bake(Mode mode, UINT size, UINT levels,
                                                     ID3D11ShaderResourceView* input) {
    const bool table = mode == Lookup;
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = desc.Height = size;
    desc.ArraySize = table ? 1 : 6;
    desc.SampleDesc.Count = 1;
    desc.MipLevels = levels;
    desc.Format = table ? DXGI_FORMAT_R16G16_FLOAT : DXGI_FORMAT_R16G16B16A16_FLOAT;
    desc.MiscFlags = table ? 0 : D3D11_RESOURCE_MISC_TEXTURECUBE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
    if (mode == Studio) {
        desc.BindFlags |= D3D11_BIND_RENDER_TARGET;
        desc.MiscFlags |= D3D11_RESOURCE_MISC_GENERATE_MIPS;
    }
    ComPtr<ID3D11Texture2D> texture;
    View result;
    ThrowIfFailed(device->CreateTexture2D(&desc, nullptr, texture.GetAddressOf()), "IBL texture");
    ThrowIfFailed(device->CreateShaderResourceView(texture.Get(), nullptr, result.GetAddressOf()), "IBL SRV");
    auto* buffer = params.Get();
    gpu->CSSetConstantBuffers(0, 1, &buffer);
    gpu->CSSetShaderResources(0, 1, &input);
    gpu->CSSetSamplers(0, 1, sampler.GetAddressOf());
    gpu->CSSetShader(table ? lutShader.Get() : cubeShader.Get(), nullptr, 0);
    const UINT slot = table ? 1 : 0;
    for (UINT mip = 0; mip < (mode == Studio ? 1u : levels); ++mip) {
        D3D11_UNORDERED_ACCESS_VIEW_DESC view{};
        view.Format = desc.Format;
        if (table) {
            view.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2D;
        } else {
            view.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2DARRAY;
            view.Texture2DArray.MipSlice = mip;
            view.Texture2DArray.ArraySize = 6;
        }
        ComPtr<ID3D11UnorderedAccessView> output;
        ThrowIfFailed(device->CreateUnorderedAccessView(texture.Get(), &view, output.GetAddressOf()), "IBL UAV");
        const UINT edge = size >> mip;
        const float rough = levels > 1 ? float(mip) / (levels - 1) : 1;
        params.SetData(gpu, {edge, mode, rough, mode == Specular ? 256u : 512u});
        gpu->CSSetUnorderedAccessViews(slot, 1, output.GetAddressOf(), nullptr);
        gpu->Dispatch((edge + 7) / 8, (edge + 7) / 8, desc.ArraySize);
        ID3D11UnorderedAccessView* empty = nullptr;
        gpu->CSSetUnorderedAccessViews(slot, 1, &empty, nullptr);
    }
    ID3D11ShaderResourceView* empty = nullptr;
    gpu->CSSetShaderResources(0, 1, &empty);
    gpu->CSSetShader(nullptr, nullptr, 0);
    if (mode == Studio) gpu->GenerateMips(result.Get());
    return result;
}

void EnvironmentLighting::Bind() const {
    ID3D11ShaderResourceView* views[] = {irradiance.Get(), prefiltered.Get(), lut.Get()};
    gpu->PSSetShaderResources(4, 3, views);
    gpu->PSSetSamplers(4, 1, sampler.GetAddressOf());
}

void EnvironmentLighting::BindSky() const {
    gpu->PSSetShaderResources(0, 1, source.GetAddressOf());
    gpu->PSSetSamplers(0, 1, sampler.GetAddressOf());
}
