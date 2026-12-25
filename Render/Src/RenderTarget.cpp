#include "Render/Inc/RenderTarget.h"

RenderTarget::RenderTarget(ID3D11Device* device, UINT width, UINT height, UINT samples)
    : m_viewport{0, 0, float(width), float(height), 0, 1} {
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.Format = Format;
    desc.ArraySize = desc.MipLevels = 1;
    desc.SampleDesc.Count = samples;
    desc.BindFlags = D3D11_BIND_RENDER_TARGET;
    if (samples == 1) {
        desc.BindFlags |= D3D11_BIND_SHADER_RESOURCE;
    }
    ThrowIfFailed(device->CreateTexture2D(&desc, nullptr, m_color.GetAddressOf()), "Scene color");
    ThrowIfFailed(device->CreateRenderTargetView(m_color.Get(), nullptr, m_target.GetAddressOf()), "Scene RTV");
    if (samples > 1) {
        desc.SampleDesc.Count = 1;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        ThrowIfFailed(device->CreateTexture2D(&desc, nullptr, m_resolved.GetAddressOf()), "Resolve target");
    }
    auto* source = m_resolved ? m_resolved.Get() : m_color.Get();
    ThrowIfFailed(device->CreateShaderResourceView(source, nullptr, m_view.GetAddressOf()), "Scene SRV");
}

void RenderTarget::Begin(ID3D11DeviceContext* context, const DepthBuffer& depth) const {
    constexpr float clear[] = {0.06f, 0.1f, 0.16f, 1};
    context->OMSetRenderTargets(1, m_target.GetAddressOf(), depth.DSV());
    context->RSSetViewports(1, &m_viewport);
    context->ClearRenderTargetView(m_target.Get(), clear);
    context->ClearDepthStencilView(depth.DSV(), D3D11_CLEAR_DEPTH, 1, 0);
}

void RenderTarget::Resolve(ID3D11DeviceContext* context) const {
    context->OMSetRenderTargets(0, nullptr, nullptr);
    if (m_resolved) {
        context->ResolveSubresource(m_resolved.Get(), 0, m_color.Get(), 0, Format);
    }
}
