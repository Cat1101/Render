#include "Render/Inc/ShadowTesselationMaterial.h"
//
// Created by kotk4 on 10.10.2024.
//

ShadowTesselationMaterial::ShadowTesselationMaterial(ID3D11Device* dev, ID3D11DeviceContext* devcon,
                                                     ShaderProgram* pShader, UINT texCount,
                                                     Texture** ppTextures, UINT domainTexCount,
                                                     Texture** ppDomainTextures) :
        ShadowDefaultMaterial(dev, devcon, pShader, texCount, ppTextures)
{
    for (UINT i = 0; i < domainTexCount; ++i) {
        m_domainTextures.push_back(*ppDomainTextures++);
    }
}

void ShadowTesselationMaterial::BindTextures() {
    ShadowDefaultMaterial::BindTextures();

    auto* tessShader = dynamic_cast<TesselationShaderProgram*>(m_shader);
    if(tessShader){
        for(Texture* texture : m_domainTextures){
            tessShader->BindDomainTexture(m_devcon, texture);
        }
    }
}
