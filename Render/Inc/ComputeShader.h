#pragma once
#include "ShaderProgram.h"

class ComputeShader {
public:
    ComputeShader(ID3D11Device* device, LPCWSTR path, LPCSTR entry) {
        const auto code = ShaderProgram::CompileShader(path, entry, "cs_5_0");
        ThrowIfFailed(device->CreateComputeShader(code->GetBufferPointer(), code->GetBufferSize(),
                                                  nullptr, shader.GetAddressOf()), "Compute shader");
    }

    void Dispatch(ID3D11DeviceContext* gpu, UINT x, UINT y, UINT z = 1) const {
        gpu->CSSetShader(shader.Get(), nullptr, 0);
        gpu->Dispatch(x, y, z);
        gpu->CSSetShader(nullptr, nullptr, 0);
    }
private:
    ComPtr<ID3D11ComputeShader> shader;
};
