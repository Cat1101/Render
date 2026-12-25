#include "Render/Inc/ShadowRenderTarget.h"

ShadowRenderTarget::ShadowRenderTarget(ID3D11Device* device, UINT size, Type type) {
    const bool cube = type == Type::Cube;
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = desc.Height = size;
    desc.ArraySize = cube ? 6 : 1;
    desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_R32_TYPELESS;
    desc.SampleDesc.Count = 1;
    desc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    desc.MiscFlags = cube ? D3D11_RESOURCE_MISC_TEXTURECUBE : 0;

    ComPtr<ID3D11Texture2D> texture;
    ThrowIfFailed(device->CreateTexture2D(&desc, nullptr, texture.GetAddressOf()),
                  "CreateTexture2D (shadow depth)");

    D3D11_DEPTH_STENCIL_VIEW_DESC depth{};
    depth.Format = DXGI_FORMAT_D32_FLOAT;
    depth.ViewDimension = cube ? D3D11_DSV_DIMENSION_TEXTURE2DARRAY : D3D11_DSV_DIMENSION_TEXTURE2D;
    for (UINT face = 0; face < desc.ArraySize; ++face) {
        if (cube) {
            depth.Texture2DArray.FirstArraySlice = face;
            depth.Texture2DArray.ArraySize = 1;
        }
        ThrowIfFailed(device->CreateDepthStencilView(texture.Get(), &depth,
                                                     m_depthViews[face].GetAddressOf()),
                      "CreateDepthStencilView (shadow depth)");
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC view{};
    view.Format = DXGI_FORMAT_R32_FLOAT;
    if (cube) {
        view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
        view.TextureCube.MipLevels = 1;
    } else {
        view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        view.Texture2D.MipLevels = 1;
    }
    ThrowIfFailed(device->CreateShaderResourceView(texture.Get(), &view, m_view.GetAddressOf()),
                  "CreateShaderResourceView (shadow depth)");

    m_viewport.Width = m_viewport.Height = static_cast<float>(size);
    m_viewport.MaxDepth = 1.0f;
}

void ShadowRenderTarget::BindAndClear(ID3D11DeviceContext* context, UINT face) const {
    auto* depth = m_depthViews.at(face).Get();
    context->OMSetRenderTargets(0, nullptr, depth);
    context->RSSetViewports(1, &m_viewport);
    context->ClearDepthStencilView(depth, D3D11_CLEAR_DEPTH, 1.0f, 0);
}
