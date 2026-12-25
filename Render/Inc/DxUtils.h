#pragma once

#include <windows.h>
#include <wrl/client.h>
#include <format>
#include <stdexcept>
#include <string_view>

using Microsoft::WRL::ComPtr;

inline void ThrowIfFailed(HRESULT result, std::string_view operation)
{
    if (FAILED(result)) {
        throw std::runtime_error(std::format(
            "{} failed (HRESULT 0x{:08X})", operation, static_cast<unsigned long>(result)
        ));
    }
}
