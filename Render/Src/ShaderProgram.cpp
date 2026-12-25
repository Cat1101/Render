#include "Render/Inc/ShaderProgram.h"
#include "Render/Inc/DxUtils.h"
#include <filesystem>

ComPtr<ID3DBlob> ShaderProgram::CompileShader(LPCWSTR fileName, LPCSTR entryPoint, LPCSTR profile)
{
    ComPtr<ID3DBlob> code;
    ComPtr<ID3DBlob> diagnostics;
    const HRESULT result = D3DCompileFromFile(
        fileName, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, entryPoint, profile,
        0, 0, code.GetAddressOf(), diagnostics.GetAddressOf()
    );

    const char* message = diagnostics ? static_cast<const char*>(diagnostics->GetBufferPointer()) : "";
    if (diagnostics) {
        OutputDebugStringA(message);
    }
    if (FAILED(result)) {
        const auto path = std::filesystem::path(fileName).string();
        ThrowIfFailed(result, std::format("D3DCompileFromFile ({} / {} / {})\n{}",
                                          path, entryPoint, profile, message));
    }
    return code;
}

ShaderProgram::ShaderProgram(ID3D11Device* dev, ID3D11DeviceContext*,
                             LPCWSTR fileName, LPCSTR vEntryPoint, LPCSTR pEntryPoint)
{
    m_vertexCode = CompileShader(fileName, vEntryPoint, "vs_5_0");

    ThrowIfFailed(dev->CreateVertexShader(m_vertexCode->GetBufferPointer(),
                                          m_vertexCode->GetBufferSize(), nullptr,
                                          m_vertexShader.GetAddressOf()), "CreateVertexShader");
    if (pEntryPoint) {
        const auto pixelCode = CompileShader(fileName, pEntryPoint, "ps_5_0");
        ThrowIfFailed(dev->CreatePixelShader(pixelCode->GetBufferPointer(),
                                             pixelCode->GetBufferSize(), nullptr,
                                             m_pixelShader.GetAddressOf()), "CreatePixelShader");
    }
}

void ShaderProgram::ActivateShader(ID3D11DeviceContext* devcon)
{
    devcon->IASetInputLayout(m_layout.Get());
    devcon->HSSetShader(nullptr, nullptr, 0);
    devcon->DSSetShader(nullptr, nullptr, 0);
    devcon->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    devcon->PSSetShader(m_pixelShader.Get(), nullptr, 0);
}

void ShaderProgram::SetInputLayout(ID3D11Device* dev, ID3D11DeviceContext*,
                                   D3D11_INPUT_ELEMENT_DESC* ied, UINT numElements)
{
    ThrowIfFailed(dev->CreateInputLayout(ied, numElements, m_vertexCode->GetBufferPointer(),
                                         m_vertexCode->GetBufferSize(),
                                         m_layout.ReleaseAndGetAddressOf()), "CreateInputLayout");
}

void ShaderProgram::BindTexture(ID3D11DeviceContext* devcon, Texture* texture) {
    ID3D11SamplerState* shaderSampler;
    ID3D11ShaderResourceView* shaderResource;
    UINT slot = texture->GetSlotNum();

    texture->GetTexture(&shaderResource, &shaderSampler);

    devcon->PSSetShaderResources(slot, 1, &shaderResource);
    devcon->PSSetSamplers(slot, 1, &shaderSampler);
}

void ShaderProgram::UnbindTexture(ID3D11DeviceContext* devcon, Texture* texture) {
    ID3D11SamplerState* shaderSampler = NULL;
    ID3D11ShaderResourceView* shaderResource = NULL;
    UINT slot = texture->GetSlotNum();

    devcon->PSSetShaderResources(slot, 1, &shaderResource);
    devcon->PSSetSamplers(slot, 1, &shaderSampler);
}

void ShaderProgram::VSSetConstantBuffer(ID3D11DeviceContext *devcon, UINT slot, ID3D11Buffer *pBuffer) {
    devcon->VSSetConstantBuffers(slot, 1, &pBuffer);
}

void ShaderProgram::PSSetConstantBuffer(ID3D11DeviceContext *devcon, UINT slot, ID3D11Buffer *pBuffer) {
    devcon->PSSetConstantBuffers(slot, 1, &pBuffer);
}
