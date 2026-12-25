#include "Render/Inc/DepthBuffer.h"

DepthBuffer::DepthBuffer(ID3D11Device* device, UINT width, UINT height, Type type, UINT samples) {
    const bool cube = type == Type::Cube;
    if ((type != Type::Scene && samples != 1) || (cube && width != height)) {
        throw std::invalid_argument("Invalid depth dimensions or sample count");
    }
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.ArraySize = cube ? 6 : 1;
    desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_R32_TYPELESS;
    desc.SampleDesc.Count = samples;
    desc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    desc.MiscFlags = cube ? D3D11_RESOURCE_MISC_TEXTURECUBE : 0;

    ComPtr<ID3D11Texture2D> texture;
    ThrowIfFailed(device->CreateTexture2D(&desc, nullptr, texture.GetAddressOf()),
                  "CreateTexture2D (depth)");

    D3D11_DEPTH_STENCIL_VIEW_DESC depth{};
    depth.Format = DXGI_FORMAT_D32_FLOAT;
    depth.ViewDimension = cube ? D3D11_DSV_DIMENSION_TEXTURE2DARRAY : D3D11_DSV_DIMENSION_TEXTURE2D;
    if (samples > 1) {
        depth.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DMS;
    }
    for (UINT face = 0; face < desc.ArraySize; ++face) {
        if (cube) {
            depth.Texture2DArray.FirstArraySlice = face;
            depth.Texture2DArray.ArraySize = 1;
        }
        ThrowIfFailed(device->CreateDepthStencilView(texture.Get(), &depth,
                                                     m_depthViews[face].GetAddressOf()),
                      "CreateDepthStencilView (depth)");
    }

    m_viewport = {0, 0, float(width), float(height), 0, 1};
    if (type == Type::Scene) {
        depth.Flags = D3D11_DSV_READ_ONLY_DEPTH;
        ThrowIfFailed(device->CreateDepthStencilView(texture.Get(), &depth, readOnly.GetAddressOf()),
                      "Read-only scene depth");
    }
    D3D11_SHADER_RESOURCE_VIEW_DESC view{};
    view.Format = DXGI_FORMAT_R32_FLOAT;
    if (cube) {
        view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
        view.TextureCube.MipLevels = 1;
    } else if (samples > 1) {
        view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
    } else {
        view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        view.Texture2D.MipLevels = 1;
    }
    ThrowIfFailed(device->CreateShaderResourceView(texture.Get(), &view, m_view.GetAddressOf()),
                  "CreateShaderResourceView (depth)");
}

void DepthBuffer::Bind(ID3D11DeviceContext* context, UINT face) const {
    auto* depth = m_depthViews.at(face).Get();
    if (!depth) throw std::out_of_range("Invalid depth face");
    context->OMSetRenderTargets(0, nullptr, depth);
    context->RSSetViewports(1, &m_viewport);
}

void DepthBuffer::BindAndClear(ID3D11DeviceContext* context, UINT face) const {
    Bind(context, face);
    Clear(context, face);
}

void DepthBuffer::Clear(ID3D11DeviceContext* context, UINT face) const {
    auto* depth = m_depthViews.at(face).Get();
    if (!depth) throw std::out_of_range("Invalid depth face");
    context->ClearDepthStencilView(depth, D3D11_CLEAR_DEPTH, 1.0f, 0);
}
