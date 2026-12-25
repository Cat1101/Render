#pragma once
#include "DxUtils.h"
#include <array>
#include <d3d11.h>

struct GpuTime {
    UINT64 frame = 0;
    bool prepass = false;
    bool tiled = false;
    double milliseconds = 0, lightingMs = 0;
};

// One disjoint interval per measured frame. Skip samples when the GPU falls behind.
class GpuTimer {
public:
    explicit GpuTimer(ID3D11Device* device);
    void Begin(ID3D11DeviceContext* gpu, bool prepass, bool tiled);
    void BeginLighting(ID3D11DeviceContext* gpu);
    void EndLighting(ID3D11DeviceContext* gpu);
    void End(ID3D11DeviceContext* gpu);
    GpuTime Poll(ID3D11DeviceContext* gpu);

private:
    struct Slot {
        ComPtr<ID3D11Query> interval, start, finish, lightingStart, lightingFinish;
        GpuTime sample;
    };
    std::array<Slot, 4> slots;
    size_t head = 0, pending = 0;
    UINT64 frame = 0;
    Slot* active = nullptr;
    GpuTime latest;
};
