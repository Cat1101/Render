//
// Created by kotk4 on 10.10.2024.
//

#ifndef RENDER_SHADOWTESSELATIONMATERIAL_H
#define RENDER_SHADOWTESSELATIONMATERIAL_H

#include "d3d11.h"
#include "ShaderProgram.h"
#include "Texture.h"
#include "DirectXMath.h"
#include "Lights/DirectionLight.h"
#include "vector"
#include "Render/Inc/ConstantBuffer.h"
#include "ConstantBufferTypes.h"
#include "ShadowDefaultMaterial.h"
#include "TesselationShaderProgram.h"

using namespace DirectX;

class ShadowTesselationMaterial : public ShadowDefaultMaterial{
private:
    std::vector<Texture*> m_domainTextures;
protected:
    void BindTextures() override;
public:
    ShadowTesselationMaterial(ID3D11Device* dev, ID3D11DeviceContext* devcon, ShaderProgram* pShader, UINT texCount,
                          Texture** ppTextures, UINT domainTexCount, Texture** ppDomainTextures);
    ~ShadowTesselationMaterial() override = default;
};

#endif //RENDER_SHADOWTESSELATIONMATERIAL_H
