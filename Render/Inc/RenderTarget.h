#pragma once
#include "DepthBuffer.h"

class RenderTarget {
public:
    RenderTarget(ID3D11Device* device, UINT width, UINT height, UINT samples);
    void Bind(ID3D11DeviceContext* context, ID3D11DepthStencilView* depth) const;
    void ClearColor(ID3D11DeviceContext* context) const;
    void Resolve(ID3D11DeviceContext* context) const;
    ID3D11ShaderResourceView* SRV() const { return m_view.Get(); }
    const D3D11_VIEWPORT& Viewport() const { return m_viewport; }
    static constexpr auto Format = DXGI_FORMAT_R16G16B16A16_FLOAT;

private:
    D3D11_VIEWPORT m_viewport;
    ComPtr<ID3D11Texture2D> m_color;
    ComPtr<ID3D11Texture2D> m_resolved;
    ComPtr<ID3D11RenderTargetView> m_target;
    ComPtr<ID3D11ShaderResourceView> m_view;
};
