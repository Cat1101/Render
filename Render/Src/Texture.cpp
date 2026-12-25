#include "Render/Inc/Texture.h"
#include "Render/Inc/DxUtils.h"
#include <memory>

#define STB_IMAGE_IMPLEMENTATION
#include "WIC/stb_image.h"

namespace {
    ComPtr<ID3D11SamplerState> CreateSampler(
        ID3D11Device* device, D3D11_TEXTURE_ADDRESS_MODE addressMode)
    {
        D3D11_SAMPLER_DESC desc{};
        desc.Filter = D3D11_FILTER_ANISOTROPIC;
        desc.MaxAnisotropy = 16;
        desc.AddressU = addressMode;
        desc.AddressV = addressMode;
        desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
        desc.MaxLOD = D3D11_FLOAT32_MAX;

        ComPtr<ID3D11SamplerState> sampler;
        ThrowIfFailed(device->CreateSamplerState(&desc, sampler.GetAddressOf()), "CreateSamplerState");
        return sampler;
    }
}

Texture::Texture(ID3D11Device* dev, ID3D11DeviceContext* devcon, LPCSTR fileName, UINT textureSlot,
                 Usage usage)
    : m_textureSlot(textureSlot)
{
    int width = 0;
    int height = 0;
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load(fileName, &width, &height, nullptr, STBI_rgb_alpha), &stbi_image_free
    );
    if (!pixels) {
        throw std::runtime_error(std::format("Cannot load texture {}: {}", fileName, stbi_failure_reason()));
    }

    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.ArraySize = 1;
    desc.Format = (usage == Usage::BaseColor || usage == Usage::Emissive)
        ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    desc.MipLevels = 0;
    desc.SampleDesc.Count = 1;

    ComPtr<ID3D11Texture2D> texture;
    ThrowIfFailed(dev->CreateTexture2D(&desc, nullptr, texture.GetAddressOf()), "CreateTexture2D");
    devcon->UpdateSubresource(texture.Get(), 0, nullptr, pixels.get(), width * 4, 0);

    ThrowIfFailed(dev->CreateShaderResourceView(texture.Get(), nullptr, m_pShaderTexture.GetAddressOf()),
                  "CreateShaderResourceView");
    devcon->GenerateMips(m_pShaderTexture.Get());

    const auto addressMode = usage == Usage::TerrainMap
        ? D3D11_TEXTURE_ADDRESS_CLAMP : D3D11_TEXTURE_ADDRESS_WRAP;
    m_pTextureSamplerState = CreateSampler(dev, addressMode);
}

Texture::Texture(ID3D11Device* dev, ID3D11DeviceContext*, ID3D11ShaderResourceView* srv, UINT textureSlot)
    : m_pShaderTexture(srv),
      m_pTextureSamplerState(CreateSampler(dev, D3D11_TEXTURE_ADDRESS_WRAP)),
      m_textureSlot(textureSlot)
{
}

void Texture::GetTexture(ID3D11ShaderResourceView** view, ID3D11SamplerState** sampler)
{
    *view = m_pShaderTexture.Get();
    *sampler = m_pTextureSamplerState.Get();
}

UINT Texture::GetSlotNum() const
{
    return m_textureSlot;
}
