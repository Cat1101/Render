#include "CommonBuffers.hlsli"

Texture2D<float4> source : register(t0);
SamplerState linearClamp : register(s0);

struct Vertex {
    float4 position : SV_Position;
    float2 uv : TEXCOORD;
};

Vertex VS(uint id : SV_VertexID)
{
    Vertex output;
    output.uv = float2((id << 1) & 2, id & 2);
    output.position = float4(output.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return output;
}

float4 PS(Vertex input) : SV_Target
{
    float3 color = source.Sample(linearClamp, input.uv).rgb;
    if (showDepth)
        return float4(color.rrr, 1);

    if (toneMap)
        color = 1 - exp(-max(color, 0) * exposure);

    color = saturate(color);
    float3 encoded = color <= 0.0031308f ? 12.92f * color : 1.055f * pow(color, 1.0f / 2.4f) - 0.055f;
    return float4(encoded, 1);
}
