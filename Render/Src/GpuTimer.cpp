#include "Render/Inc/GpuTimer.h"

GpuTimer::GpuTimer(ID3D11Device* device) {
    const D3D11_QUERY_DESC interval{D3D11_QUERY_TIMESTAMP_DISJOINT};
    const D3D11_QUERY_DESC stamp{D3D11_QUERY_TIMESTAMP};
    for (auto& slot : slots) {
        ThrowIfFailed(device->CreateQuery(&interval, slot.interval.GetAddressOf()), "GPU interval");
        ThrowIfFailed(device->CreateQuery(&stamp, slot.start.GetAddressOf()), "GPU start");
        ThrowIfFailed(device->CreateQuery(&stamp, slot.lightingStart.GetAddressOf()), "Lighting start");
        ThrowIfFailed(device->CreateQuery(&stamp, slot.lightingFinish.GetAddressOf()), "Lighting finish");
        ThrowIfFailed(device->CreateQuery(&stamp, slot.finish.GetAddressOf()), "GPU finish");
    }
}

void GpuTimer::Begin(ID3D11DeviceContext* gpu, bool prepass, bool tiled) {
    Poll(gpu);
    ++frame;
    if (pending == slots.size()) return;
    active = &slots[(head + pending) % slots.size()];
    active->sample = {frame, prepass, tiled};
    gpu->Begin(active->interval.Get());
    gpu->End(active->start.Get());
}

void GpuTimer::BeginLighting(ID3D11DeviceContext* gpu) {
    if (active) gpu->End(active->lightingStart.Get());
}

void GpuTimer::EndLighting(ID3D11DeviceContext* gpu) {
    if (active) gpu->End(active->lightingFinish.Get());
}

void GpuTimer::End(ID3D11DeviceContext* gpu) {
    if (!active) return;
    gpu->End(active->finish.Get());
    gpu->End(active->interval.Get());
    ++pending;
    active = nullptr;
}

GpuTime GpuTimer::Poll(ID3D11DeviceContext* gpu) {
    const auto ready = [&](ID3D11Query* query, auto& data) {
        const auto hr = gpu->GetData(query, &data, sizeof(data), D3D11_ASYNC_GETDATA_DONOTFLUSH);
        ThrowIfFailed(hr, "GPU timing query");
        return hr == S_OK;
    };
    while (pending) {
        const auto& slot = slots[head];
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT clock{};
        UINT64 start, finish, lightingStart, lightingFinish;
        if (!ready(slot.interval.Get(), clock) || !ready(slot.start.Get(), start) ||
            !ready(slot.lightingStart.Get(), lightingStart) || !ready(slot.lightingFinish.Get(), lightingFinish) ||
            !ready(slot.finish.Get(), finish)) break;
        if (!clock.Disjoint && clock.Frequency && finish >= start && lightingFinish >= lightingStart) {
            latest = slot.sample;
            latest.lightingMs = 1000.0 * double(lightingFinish - lightingStart) / double(clock.Frequency);
            latest.milliseconds = 1000.0 * double(finish - start) / double(clock.Frequency);
        }
        head = (head + 1) % slots.size();
        --pending;
    }
    return latest;
}
