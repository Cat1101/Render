cbuffer cbPerObject : register(b0)
{
    float4x4 cameraMatrix;
    float4x4 modelMatrix;
    float4x4 lightMatrix;
    float3 viewDir;
    float padding;
};

TextureCube cubemap;
SamplerState cubemapSample : register(s0);

struct VertexIn
{
     float4 vPosition : POSITION;
     float2 vTexCoord : TEXCOORD;
};

struct VertexOut
{
    float4 vCameraPosition : SV_POSITION;
    float3 vPosition : POSITION;
    float2 vTexCoord : TEXCOORD;
};

VertexOut VS(VertexIn vin)
{
    VertexOut vout;

    vout.vCameraPosition = mul(cameraMatrix, float4(vin.vPosition.xyz, 0.0f)).xyww;

    vout.vPosition = vin.vPosition.xyz;
    vout.vTexCoord = vin.vTexCoord;

    return vout;
}

float4 PS(VertexOut pin) : SV_Target
{
    return cubemap.Sample(cubemapSample, pin.vPosition);
}
