#include "CommonBuffers.hlsli"

Texture2D<float> sceneDepth : register(t13);
Texture2DMS<float> sceneDepthMS : register(t14);
RWStructuredBuffer<uint2> grid : register(u0);
RWStructuredBuffer<uint> indices : register(u1);

groupshared uint minZ, maxZ;
groupshared uint masks[8];
groupshared uint offsets[8];
groupshared uint accepted;

void IncludeDepth(float z)
{
    if (z < 1.0f) {
        // Positive IEEE floats preserve their order when compared as unsigned integers.
        InterlockedMin(minZ, asuint(z));
        InterlockedMax(maxZ, asuint(z));
    }
}

float ViewZ(uint bits)
{
    float4 p = mul(inverseProjection, float4(0, 0, asfloat(bits), 1));
    return p.z / p.w;
}

float2 Slopes(float2 pixel)
{
    float2 ndc = pixel / viewportSize * float2(2, -2) + float2(-1, 1);
    float4 ray = mul(inverseProjection, float4(ndc, 0, 1));
    return ray.xy / ray.z;
}

bool Intersects(uint id, float4 planes, float4 lengths, float nearZ, float farZ)
{
    float4 sphere;
    if (id < pointLightCount) {
        PointLight p = pointLights[id];
        sphere = float4(p.pos, p.range);
    } else {
        SpotLight s = spotLights[id - pointLightCount];
        sphere = float4(s.pos, s.range);
    }
    float3 c = mul(tileView, float4(sphere.xyz, 1)).xyz;
    float radius = sphere.w + 0.001f;
    if (c.z + radius < nearZ || c.z - radius > farZ) return false;
    float4 distances = float4(c.x, -c.x, c.y, -c.y) - planes * c.z;
    return all(distances >= -radius * lengths);
}

void Cull(uint2 tile, uint lane)
{
    GroupMemoryBarrierWithGroupSync();
    uint tileIndex = tile.y * tileColumns + tile.x;
    uint start = tileIndex * tileCapacity;
    if (minZ == asuint(1.0f)) {
        if (lane == 0) grid[tileIndex] = uint2(start, 0);
        return;
    }

    // Expand by a pixel for MSAA edge samples and extrapolated pixel centres.
    float2 topLeft = Slopes(float2(tile * tileSize) - 1);
    float2 bottomRight = Slopes(float2((tile + 1) * tileSize) + 1);
    float4 planes = float4(topLeft.x, -bottomRight.x, bottomRight.y, -topLeft.y);
    float4 lengths = sqrt(1 + planes * planes);
    float nearZ = ViewZ(minZ) * 0.999f;
    float farZ = ViewZ(maxZ) * 1.001f;

    // Compact batches in ascending light order to match Forward's floating-point sum.
    for (uint base = 0; base < pointLightCount + spotLightCount; base += 256) {
        if (lane < 8) masks[lane] = 0;
        GroupMemoryBarrierWithGroupSync();
        uint id = base + lane;
        uint word = lane / 32;
        uint bit = 1u << (lane % 32);
        if (id < pointLightCount + spotLightCount) {
            if (Intersects(id, planes, lengths, nearZ, farZ))
                InterlockedOr(masks[word], bit);
        }
        GroupMemoryBarrierWithGroupSync();
        if (lane == 0) {
            [unroll] for (uint w = 0; w < 8; ++w) {
                offsets[w] = accepted;
                accepted += countbits(masks[w]);
            }
        }
        GroupMemoryBarrierWithGroupSync();
        uint slot = offsets[word] + countbits(masks[word] & (bit - 1));
        if ((masks[word] & bit) && slot < tileCapacity)
            indices[start + slot] = id;
        GroupMemoryBarrierWithGroupSync();
    }
    // Preserve the actual count on overflow so the PS can use the full list.
    if (lane == 0) grid[tileIndex] = uint2(start, accepted);
}

void Init(uint lane)
{
    if (lane == 0) {
        minZ = asuint(1.0f);
        maxZ = 0;
        accepted = 0;
    }
    GroupMemoryBarrierWithGroupSync();
}

[numthreads(16, 16, 1)]
void CullSingle(uint3 tile : SV_GroupID, uint3 pixel : SV_DispatchThreadID, uint lane : SV_GroupIndex)
{
    Init(lane);
    if (all(pixel.xy < viewportSize)) IncludeDepth(sceneDepth.Load(int3(pixel.xy, 0)));
    Cull(tile.xy, lane);
}

[numthreads(16, 16, 1)]
void CullMS(uint3 tile : SV_GroupID, uint3 pixel : SV_DispatchThreadID, uint lane : SV_GroupIndex)
{
    Init(lane);
    if (all(pixel.xy < viewportSize)) {
        for (uint i = 0; i < sampleCount; ++i) IncludeDepth(sceneDepthMS.Load(pixel.xy, i));
    }
    Cull(tile.xy, lane);
}
