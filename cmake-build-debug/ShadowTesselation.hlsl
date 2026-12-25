cbuffer ShadowRenderCB : register(b0)
{
    float4x4 lightMatrix;
    float4x4 modelMatrix;
};

#include "Terrain.hlsli"

[domain("tri")]
float4 DShader(PatchTess patchTess, float3 bary : SV_DomainLocation,
               OutputPatch<ControlPoint, 3> tri) : SV_POSITION
{
    float2 uv;
    float3 position = TerrainPosition(tri, bary, uv);
    return mul(lightMatrix, float4(position, 1.0f));
}
