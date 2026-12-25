#pragma once
#include "ConstantBuffer.h"

class EnvironmentLighting {
public:
    EnvironmentLighting(ID3D11Device* device, ID3D11DeviceContext* context, LPCWSTR path);
    void LoadDDS(LPCWSTR path);
    void UseStudio();
    void Bind() const;
    void BindSky() const;
    ID3D11ShaderResourceView* Lut() const { return lut.Get(); }
    ID3D11ShaderResourceView* Source() const { return source.Get(); }

private:
    struct BakeCB { UINT size, mode; float roughness; UINT samples; };
    enum Mode : UINT { Studio, Diffuse, Specular, Lookup };
    using View = ComPtr<ID3D11ShaderResourceView>;
    View Bake(Mode mode, UINT size, UINT levels, ID3D11ShaderResourceView* input = nullptr);
    void SetEnvironment(View next);

    ID3D11Device* device;
    ID3D11DeviceContext* gpu;
    ConstantBuffer<BakeCB> params;
    ComPtr<ID3D11SamplerState> sampler;
    ComPtr<ID3D11ComputeShader> cubeShader, lutShader;
    View source, irradiance, prefiltered, lut;
};
