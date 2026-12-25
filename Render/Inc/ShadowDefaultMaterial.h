//
// Created by kotk4 on 10.10.2024.
//

#ifndef RENDER_SHADOWDEFAULTMATERIAL_H
#define RENDER_SHADOWDEFAULTMATERIAL_H

#include "d3d11.h"
#include "ShaderProgram.h"
#include "Texture.h"
#include "DirectXMath.h"
#include "vector"
#include "Render/Inc/ConstantBuffer.h"
#include "ConstantBufferTypes.h"

using namespace DirectX;

class ShadowDefaultMaterial{
private:
    ConstantBuffer<ShadowRenderCB> m_transformCBuffer;

    // The caller owns the textures and shader for the lifetime of the material.
    std::vector<Texture*> m_textures;
protected:
    virtual void BindTextures();

    ID3D11DeviceContext* m_devcon;
    ShaderProgram* m_shader;
public:
    ShadowDefaultMaterial(ID3D11Device* dev, ID3D11DeviceContext* devcon, ShaderProgram* pShader, UINT texCount,
            Texture** ppTextures);
    virtual ~ShadowDefaultMaterial() = default;

    void Render(const XMFLOAT4X4& lightMatrix, const XMFLOAT4X4& modelTransform);
};

#endif //RENDER_SHADOWDEFAULTMATERIAL_H
