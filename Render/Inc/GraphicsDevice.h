#pragma once

#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

class GraphicsDevice
{
public:
    GraphicsDevice() = default;
    ~GraphicsDevice() = default;

    GraphicsDevice(const GraphicsDevice&) = delete;

    GraphicsDevice& operator=(const GraphicsDevice&) = delete;

    void Initialize(HWND hwnd);
    void Shutdown();

    void Resize(UINT width, UINT height);

    void BindBackBuffer();

    void ClearBackBuffer(
        const float color[4]
    );

    void ClearDepthBuffer();

    void Present(bool vsync = true);

    ID3D11Device* GetDevice() const;

    ID3D11DeviceContext* GetContext() const;

    ID3D11RenderTargetView* GetBackBuffer() const;

    ID3D11DepthStencilView* GetDepthStencilView() const;

    const D3D11_VIEWPORT& GetViewport() const;

    UINT GetWidth() const;
    UINT GetHeight() const;

private:
    void CreateDeviceAndSwapChain(HWND hwnd);

    void CreateBackBuffer();

    void CreateDepthBuffer();

    void CreateViewport();

private:
    ComPtr<ID3D11Device> m_device;
    ComPtr<ID3D11DeviceContext> m_context;
    ComPtr<IDXGISwapChain> m_swapChain;

    ComPtr<ID3D11RenderTargetView> m_backBuffer;

    ComPtr<ID3D11Texture2D> m_depthBuffer;
    ComPtr<ID3D11DepthStencilView> m_depthView;

    D3D11_VIEWPORT m_viewport{};

    UINT m_width = 0;
    UINT m_height = 0;
    DXGI_SAMPLE_DESC m_samples{4, 0};
};
