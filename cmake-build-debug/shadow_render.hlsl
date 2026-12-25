cbuffer ShadowRenderCB : register(b0)
{
    float4x4 lightMatrix;
    float4x4 modelMatrix;
};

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
    return mul(lightMatrix, mul(modelMatrix, input.vPosition));
}
