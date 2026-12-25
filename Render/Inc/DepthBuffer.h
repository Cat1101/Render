#pragma once

#include <array>
#include <d3d11.h>
#include "DxUtils.h"

class DepthBuffer {
public:
    enum class Type { Scene, Shadow, Cube };

    DepthBuffer(ID3D11Device* device, UINT width, UINT height, Type type, UINT samples = 1);
    ID3D11DepthStencilView* DSV() const { return m_depthViews.front().Get(); }
    ID3D11DepthStencilView* ReadOnlyDSV() const { return readOnly.Get(); }
    void Bind(ID3D11DeviceContext* context, UINT face = 0) const;
    void Clear(ID3D11DeviceContext* context, UINT face = 0) const;
    void BindAndClear(ID3D11DeviceContext* context, UINT face = 0) const;
    ID3D11ShaderResourceView* SRV() const { return m_view.Get(); }

private:
    ComPtr<ID3D11DepthStencilView> readOnly;
    ComPtr<ID3D11ShaderResourceView> m_view;
    std::array<ComPtr<ID3D11DepthStencilView>, 6> m_depthViews;
    D3D11_VIEWPORT m_viewport{};
};
