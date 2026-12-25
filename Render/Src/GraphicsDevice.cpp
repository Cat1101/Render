#include "Render/Inc/GraphicsDevice.h"
#include "Render/Inc/DxUtils.h"

void GraphicsDevice::Initialize(HWND hwnd) {
    CreateDeviceAndSwapChain(hwnd);
    CreateBackBuffer();
    CreateDepthBuffer();
    CreateViewport();

    BindBackBuffer();
}

void GraphicsDevice::Shutdown() {
    if (m_context) {
        m_context->ClearState();
    }
    m_backBuffer.Reset();
    m_depthView.Reset();
    m_depthBuffer.Reset();
    m_swapChain.Reset();
    m_context.Reset();
    m_device.Reset();
    m_width = m_height = 0;
    m_viewport = {};
}

void GraphicsDevice::Resize(UINT width, UINT height) {
    if (!width || !height || (width == m_width && height == m_height)) {
        return;
    }

    m_context->OMSetRenderTargets(0, nullptr, nullptr);
    m_backBuffer.Reset();
    m_depthView.Reset();
    m_depthBuffer.Reset();

    ThrowIfFailed(m_swapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0),
                  "ResizeBuffers");
    CreateBackBuffer();
    CreateDepthBuffer();
    CreateViewport();
    BindBackBuffer();
}

void GraphicsDevice::BindBackBuffer() {
    m_context->OMSetRenderTargets(
        1,
        m_backBuffer.GetAddressOf(),
        m_depthView.Get()
    );

    m_context->RSSetViewports(
        1,
        &m_viewport
    );
}

void GraphicsDevice::ClearBackBuffer(const float color[4]) {
    m_context->ClearRenderTargetView(m_backBuffer.Get(), color);
}

void GraphicsDevice::ClearDepthBuffer() {
    m_context->ClearDepthStencilView(
       m_depthView.Get(),
       D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL,
       1.0f,
       0
   );
}

void GraphicsDevice::Present(bool vsync) {
    ThrowIfFailed(m_swapChain->Present(vsync ? 1 : 0, 0), "Present");
}

ID3D11Device* GraphicsDevice::GetDevice() const {
    return m_device.Get();
}

ID3D11DeviceContext* GraphicsDevice::GetContext() const {
    return m_context.Get();
}

ID3D11RenderTargetView* GraphicsDevice::GetBackBuffer() const {
    return m_backBuffer.Get();
}

ID3D11DepthStencilView* GraphicsDevice::GetDepthStencilView() const {
    return m_depthView.Get();
}

const D3D11_VIEWPORT& GraphicsDevice::GetViewport() const {
    return m_viewport;
}

UINT GraphicsDevice::GetWidth() const { return m_width; }

UINT GraphicsDevice::GetHeight() const { return m_height; }

void GraphicsDevice::CreateDeviceAndSwapChain(HWND hwnd) {
    DXGI_SWAP_CHAIN_DESC swapChainDesc{};
    swapChainDesc.BufferCount = 1;
    swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.OutputWindow = hwnd;
    swapChainDesc.SampleDesc = m_samples;
    swapChainDesc.Windowed = TRUE;

    constexpr D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    const auto createDevice = [&](UINT flags) {
        return D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
            &level, 1, D3D11_SDK_VERSION, &swapChainDesc,
            m_swapChain.ReleaseAndGetAddressOf(), m_device.ReleaseAndGetAddressOf(),
            nullptr, m_context.ReleaseAndGetAddressOf()
        );
    };

    UINT flags = 0;
#ifdef _DEBUG
    flags = D3D11_CREATE_DEVICE_DEBUG;
#endif
    HRESULT result = createDevice(flags);
    if (result == DXGI_ERROR_SDK_COMPONENT_MISSING && flags) {
        flags = 0;
        result = createDevice(flags);
    }
    if (FAILED(result) && swapChainDesc.SampleDesc.Count > 1) {
        swapChainDesc.SampleDesc = {1, 0};
        result = createDevice(flags);
    }
    ThrowIfFailed(result, "D3D11CreateDeviceAndSwapChain");
}

void GraphicsDevice::CreateBackBuffer() {
    ComPtr<ID3D11Texture2D> texture;
    ThrowIfFailed(m_swapChain->GetBuffer(0, IID_PPV_ARGS(texture.GetAddressOf())),
                  "GetBuffer (back buffer)");
    D3D11_TEXTURE2D_DESC desc{};
    texture->GetDesc(&desc);
    m_width = desc.Width;
    m_height = desc.Height;
    m_samples = desc.SampleDesc;

    ThrowIfFailed(m_device->CreateRenderTargetView(texture.Get(), nullptr, m_backBuffer.GetAddressOf()),
                  "CreateRenderTargetView (back buffer)");
}

void GraphicsDevice::CreateDepthBuffer() {
    D3D11_TEXTURE2D_DESC depthStencilDesc{};

    depthStencilDesc.Width = m_width;
    depthStencilDesc.Height = m_height;
    depthStencilDesc.MipLevels = 1;
    depthStencilDesc.ArraySize = 1;
    depthStencilDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthStencilDesc.SampleDesc = m_samples;
    depthStencilDesc.Usage = D3D11_USAGE_DEFAULT;
    depthStencilDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    ThrowIfFailed(m_device->CreateTexture2D(&depthStencilDesc, nullptr, m_depthBuffer.GetAddressOf()),
                  "CreateTexture2D (scene depth)");
    ThrowIfFailed(m_device->CreateDepthStencilView(m_depthBuffer.Get(), nullptr,
        m_depthView.GetAddressOf()),
                  "CreateDepthStencilView (scene depth)");
}

void GraphicsDevice::CreateViewport() {
    m_viewport.TopLeftX = 0.0f;
    m_viewport.TopLeftY = 0.0f;

    m_viewport.Width = static_cast<float>(m_width);
    m_viewport.Height = static_cast<float>(m_height);

    m_viewport.MinDepth = 0.0f;
    m_viewport.MaxDepth = 1.0f;
}
