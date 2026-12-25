#include "Lighting.hlsli"

struct VS_INPUT
{
    float4 vPosition : POSITION;
    float2 vTexCoord : TEXCOORD;
    float3 vNormal : NORMAL;
    float3 vTangent : TAN;
    float3 vBitangent : BITAN;
};

LitVertex VShader(VS_INPUT input)
{
    LitVertex vout;

    float3 T = normalize(mul(modelMatrix, float4(input.vTangent, 0.0f)).xyz);
    float3 B = normalize(mul(modelMatrix, float4(input.vBitangent, 0.0f)).xyz);
    float3 N = normalize(mul(modelMatrix, float4(input.vNormal, 0.0f)).xyz);

    float3x3 TBN = float3x3(T, B, N);

    float4 modelPos = mul(modelMatrix, input.vPosition);

    vout.vCameraPosition = mul(cameraMatrix, modelPos);
    vout.vLightSpacePosition = mul(lightMatrix, modelPos);
    vout.vPosition = modelPos.xyz;
    vout.vTexCoord = input.vTexCoord;
    vout.viewDir = normalize(cameraPosition - modelPos.xyz);
    vout.tbn = TBN;

    return vout;
}
