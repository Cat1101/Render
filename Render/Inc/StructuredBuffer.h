#pragma once
#include "DxUtils.h"
#include <d3d11.h>
#include <span>
#include <type_traits>

template<class T>
class StructuredBuffer {
    static_assert(std::is_trivially_copyable_v<T> && sizeof(T) % 4 == 0);
public:
    void Initialize(ID3D11Device* device, size_t count, bool writable = false) {
        if (!count || count > UINT_MAX / sizeof(T)) throw std::length_error("Structured buffer size");
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth = UINT(count * sizeof(T));
        desc.StructureByteStride = sizeof(T);
        desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        if (writable) desc.BindFlags |= D3D11_BIND_UNORDERED_ACCESS;
        ThrowIfFailed(device->CreateBuffer(&desc, nullptr, buffer.ReleaseAndGetAddressOf()), "Structured buffer");
        ThrowIfFailed(device->CreateShaderResourceView(buffer.Get(), nullptr, srv.ReleaseAndGetAddressOf()),
                      "Structured SRV");
        uav.Reset();
        if (writable)
            ThrowIfFailed(device->CreateUnorderedAccessView(buffer.Get(), nullptr, uav.GetAddressOf()),
                          "Structured UAV");
        capacity = count;
    }

    void Update(ID3D11Device* device, ID3D11DeviceContext* gpu, std::span<const T> data) {
        if (data.empty()) return;
        if (data.size() > capacity) Initialize(device, data.size());
        const D3D11_BOX region{0, 0, 0, UINT(data.size_bytes()), 1, 1};
        gpu->UpdateSubresource(buffer.Get(), 0, &region, data.data(), 0, 0);
    }

    ID3D11ShaderResourceView* SRV() const { return srv.Get(); }
    ID3D11UnorderedAccessView* UAV() const { return uav.Get(); }

private:
    size_t capacity = 0;
    ComPtr<ID3D11Buffer> buffer;
    ComPtr<ID3D11ShaderResourceView> srv;
    ComPtr<ID3D11UnorderedAccessView> uav;
};
