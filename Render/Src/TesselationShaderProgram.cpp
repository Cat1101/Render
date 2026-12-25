#include "Render/Inc/TesselationShaderProgram.h"
#include "Render/Inc/DxUtils.h"

TesselationShaderProgram::TesselationShaderProgram(ID3D11Device* dev, ID3D11DeviceContext* devcon, LPCWSTR pFileName,
                                                   LPCSTR vEntryPoint, LPCSTR pEntryPoint, LPCSTR hEntryPoint,
                                                   LPCSTR dEntryPoint)
                                                   : ShaderProgram(dev, devcon, pFileName, vEntryPoint, pEntryPoint)
{
    const auto hullCode = CompileShader(pFileName, hEntryPoint, "hs_5_0");
    const auto domainCode = CompileShader(pFileName, dEntryPoint, "ds_5_0");

    ThrowIfFailed(dev->CreateHullShader(hullCode->GetBufferPointer(), hullCode->GetBufferSize(),
                                        nullptr, m_hullShader.GetAddressOf()), "CreateHullShader");
    ThrowIfFailed(dev->CreateDomainShader(domainCode->GetBufferPointer(), domainCode->GetBufferSize(),
                                          nullptr, m_domainShader.GetAddressOf()), "CreateDomainShader");
}

void TesselationShaderProgram::ActivateShader(ID3D11DeviceContext* devcon) {
    ShaderProgram::ActivateShader(devcon);
    devcon->HSSetShader(m_hullShader.Get(), nullptr, 0);
    devcon->DSSetShader(m_domainShader.Get(), nullptr, 0);
}

void TesselationShaderProgram::VSSetConstantBuffer(ID3D11DeviceContext *devcon, UINT slot, ID3D11Buffer *pBuffer) {
    ShaderProgram::VSSetConstantBuffer(devcon, slot, pBuffer);
    devcon->DSSetConstantBuffers(slot, 1, &pBuffer);
}

void TesselationShaderProgram::BindDomainTexture(ID3D11DeviceContext *devcon, Texture *texture) {
    ID3D11SamplerState* shaderSampler;
    ID3D11ShaderResourceView* shaderResource;
    UINT slot = texture->GetSlotNum();

    texture->GetTexture(&shaderResource, &shaderSampler);

    devcon->DSSetShaderResources(slot, 1, &shaderResource);
    devcon->DSSetSamplers(slot, 1, &shaderSampler);
}

void TesselationShaderProgram::UnbindDomainTexture(ID3D11DeviceContext *devcon, Texture *texture) {
    ID3D11SamplerState* shaderSampler = NULL;
    ID3D11ShaderResourceView* shaderResource = NULL;
    UINT slot = texture->GetSlotNum();

    devcon->DSSetShaderResources(slot, 1, &shaderResource);
    devcon->DSSetSamplers(slot, 1, &shaderSampler);
}
