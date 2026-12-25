#include "Lighting.hlsli"
#include "Terrain.hlsli"

Texture2D terrainNormal : register(t1);
SamplerState terrainNormalSample : register(s1);

[domain("tri")]
LitVertex DShader(PatchTess patchTess, float3 bary : SV_DomainLocation, OutputPatch<ControlPoint, 3> tri)
{
    LitVertex dout;
    dout.vPosition = TerrainPosition(tri, bary, dout.vTexCoord);
    dout.viewDir = normalize(cameraPosition - dout.vPosition);
    float3x3 basis = bary.x * tri[0].tbn + bary.y * tri[1].tbn + bary.z * tri[2].tbn;
    float3 mapNormal = terrainNormal.SampleLevel(terrainNormalSample, dout.vTexCoord, 0).xyz * 2.0f - 1.0f;
    float3 n = normalize(mul(mapNormal, basis));
    float3 t = normalize(basis[0] - n * dot(n, basis[0]));
    float3 b = cross(n, t);
    if (dot(b, basis[1]) < 0.0f)
        b = -b;

    dout.tbn = float3x3(t, b, n);
    dout.vCameraPosition = mul(cameraMatrix, float4(dout.vPosition, 1.0f));
    dout.vLightSpacePosition = mul(lightMatrix, float4(dout.vPosition, 1.0f));
    dout.vTexCoord *= 3.0f;
    return dout;
}
