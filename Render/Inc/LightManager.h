#pragma once
#include "StructuredBuffer.h"
#include "Lights/PointLight.h"
#include "Lights/SpotLight.h"
#include <vector>

class LightManager {
public:
    explicit LightManager(ID3D11Device* device) : device(device) {
        pointBuffer.Initialize(device, 1);
        spotBuffer.Initialize(device, 1);
    }

    void UpdateGPU(ID3D11DeviceContext* gpu, FrameCB& frame, const PointLight& primary,
                   std::span<const PointLightShaderData> extra, std::span<const SpotLight> spots,
                   bool direct, bool headlights) {
        points.clear();
        cones.clear();
        if (direct) {
            points.push_back(primary.GetLightShaderData());
            points.insert(points.end(), extra.begin(), extra.end());
            if (headlights) {
                for (const auto& spot : spots) cones.push_back(spot.GetLightShaderData());
            }
        }
        pointBuffer.Update(device.Get(), gpu, points);
        spotBuffer.Update(device.Get(), gpu, cones);
        frame.pointLightCount = UINT(points.size());
        frame.spotLightCount = UINT(cones.size());
    }

    void Bind(ID3D11DeviceContext* gpu) const {
        ID3D11ShaderResourceView* lights[] = {pointBuffer.SRV(), spotBuffer.SRV()};
        gpu->PSSetShaderResources(9, 2, lights);
        gpu->CSSetShaderResources(9, 2, lights);
    }

private:
    ComPtr<ID3D11Device> device;
    std::vector<PointLightShaderData> points;
    std::vector<SpotLightShaderData> cones;
    StructuredBuffer<PointLightShaderData> pointBuffer;
    StructuredBuffer<SpotLightShaderData> spotBuffer;
};
