#include "CommonBuffers.hlsli"

struct VS_INPUT
{
    float4 vPosition : POSITION;
    float2 vTexCoord : TEXCOORD;
    float3 vNormal : NORMAL;
    float3 vTangent : TAN;
    float3 vBitangent : BITAN;
};

float4 VShader(VS_INPUT input) : SV_POSITION
{
    return mul(cameraMatrix, mul(modelMatrix, input.vPosition));
}
