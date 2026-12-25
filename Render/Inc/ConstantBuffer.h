#pragma once

#include <cstring>
#include <type_traits>
#include <d3d11.h>
#include "DxUtils.h"

template<typename T>
class ConstantBuffer {
    static_assert(sizeof(T) % 16 == 0, "Constant buffer size must be a multiple of 16 bytes");
    static_assert(std::is_trivially_copyable_v<T>);

public:
    explicit ConstantBuffer(ID3D11Device* device)
    {
        D3D11_BUFFER_DESC desc{};
        desc.Usage = D3D11_USAGE_DYNAMIC;
        desc.ByteWidth = sizeof(T);
        desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

        ThrowIfFailed(device->CreateBuffer(&desc, nullptr, m_buffer.GetAddressOf()),
                      "CreateBuffer (constant buffer)");
    }

    ID3D11Buffer* Get() const
    {
        return m_buffer.Get();
    }

    void SetData(ID3D11DeviceContext* context, const T& data)
    {
        D3D11_MAPPED_SUBRESOURCE mapped{};
        ThrowIfFailed(context->Map(m_buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped),
                      "Map (constant buffer)");
        std::memcpy(mapped.pData, &data, sizeof(T));
        context->Unmap(m_buffer.Get(), 0);
    }

private:
    ComPtr<ID3D11Buffer> m_buffer;
};
