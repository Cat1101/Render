//
// Created by kotk4 on 21.09.2024.
//

#ifndef RENDER_TESSELATIONSHADERPROGRAM_H
#define RENDER_TESSELATIONSHADERPROGRAM_H

#include "ShaderProgram.h"

class TesselationShaderProgram : public ShaderProgram{
private:
    ComPtr<ID3D11HullShader> m_hullShader;
    ComPtr<ID3D11DomainShader> m_domainShader;
public:
    TesselationShaderProgram(ID3D11Device* dev, ID3D11DeviceContext* devcon,
            LPCWSTR pFileName, LPCSTR vEntryPoint, LPCSTR pEntryPoint, LPCSTR hEntryPoint, LPCSTR dEntryPoint);
    ~TesselationShaderProgram() override = default;

    void ActivateShader(ID3D11DeviceContext* devcon) override;
    void VSSetConstantBuffer(ID3D11DeviceContext* devcon, UINT slot, ID3D11Buffer* pBuffer) override;

    void BindDomainTexture(ID3D11DeviceContext* devcon, Texture* texture);
    void UnbindDomainTexture(ID3D11DeviceContext* devcon, Texture* texture);
};

#endif //RENDER_TESSELATIONSHADERPROGRAM_H
