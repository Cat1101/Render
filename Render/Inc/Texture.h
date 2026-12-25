//
// Created by kotk4 on 28.08.2024.
//

#ifndef RENDER_TEXTURE_H
#define RENDER_TEXTURE_H

#include "DxUtils.h"
#include "d3d11shader.h"
#include "d3d11.h"

class Texture{
protected:
    ComPtr<ID3D11ShaderResourceView> m_pShaderTexture;
    ComPtr<ID3D11SamplerState> m_pTextureSamplerState;

    UINT m_textureSlot{};
public:
    enum class Usage { Linear, BaseColor, Emissive, TerrainMap };

    Texture() = default;
    Texture(ID3D11Device* dev, ID3D11DeviceContext* devcon, ID3D11ShaderResourceView* srv, UINT textureSlot);
    Texture(ID3D11Device* dev, ID3D11DeviceContext* devcon, LPCSTR fileName, UINT textureSlot,
            Usage usage = Usage::Linear);
    virtual ~Texture() = default;

    void GetTexture(ID3D11ShaderResourceView** ppShaderTexture, ID3D11SamplerState** ppTextureSamplerState);
    ID3D11ShaderResourceView* SRV() const { return m_pShaderTexture.Get(); }
    UINT GetSlotNum() const;
};

#endif //RENDER_TEXTURE_H
