#include "Render/Inc/DDSTexture.h"
#include "Render/Inc/DxUtils.h"
#include <filesystem>

DDSTexture::DDSTexture(ID3D11Device* dev, LPCWSTR fileName, UINT textureSlot)
{
    ThrowIfFailed(CreateDDSTextureFromFile(dev, fileName, nullptr, m_pShaderTexture.GetAddressOf()),
                  "CreateDDSTextureFromFile: " + std::filesystem::path(fileName).string());

    D3D11_SAMPLER_DESC desc{};
    desc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    desc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    desc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    desc.MaxAnisotropy = 1;
    m_textureSlot = textureSlot;

    ThrowIfFailed(dev->CreateSamplerState(&desc, m_pTextureSamplerState.GetAddressOf()),
                  "CreateSamplerState (DDS)");
}
