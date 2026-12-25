Texture2D displacement : register(t0);
SamplerState displacementSample : register(s0);

struct VS_INPUT
{
    float4 vPosition : POSITION;
    float2 vTexCoord : TEXCOORD;
    float3 vNormal : NORMAL;
    float3 vTangent : TAN;
    float3 vBitangent : BITAN;
};

struct ControlPoint
{
    float3 vPosition : POSITION;
    float2 vTexCoord : TEXCOORD;
    float3x3 tbn : TBN;
};

struct PatchTess
{
    float Edges[3] : SV_TessFactor;
    float Inside : SV_InsideTessFactor;
};

ControlPoint VShader(VS_INPUT input)
{
    ControlPoint result;
    result.vPosition = mul(modelMatrix, input.vPosition).xyz;
    result.vTexCoord = input.vTexCoord;
    float3 t = normalize(mul((float3x3)modelMatrix, input.vTangent));
    float3 b = normalize(mul((float3x3)modelMatrix, input.vBitangent));
    float3 n = normalize(mul((float3x3)modelMatrix, input.vNormal));
    result.tbn = float3x3(t, b, n);
    return result;
}

PatchTess PatchHS(InputPatch<ControlPoint, 3> patch)
{
    PatchTess result;
    result.Edges[0] = result.Edges[1] = result.Edges[2] = result.Inside = 24.0f;
    return result;
}

[domain("tri")]
[partitioning("integer")]
[outputtopology("triangle_cw")]
[outputcontrolpoints(3)]
[patchconstantfunc("PatchHS")]
ControlPoint HShader(InputPatch<ControlPoint, 3> patch, uint id : SV_OutputControlPointID)
{
    return patch[id];
}

float3 TerrainPosition(const OutputPatch<ControlPoint, 3> tri, float3 bary, out float2 uv)
{
    uv = bary.x * tri[0].vTexCoord + bary.y * tri[1].vTexCoord + bary.z * tri[2].vTexCoord;
    float3 position = bary.x * tri[0].vPosition + bary.y * tri[1].vPosition + bary.z * tri[2].vPosition;
    float h = displacement.SampleLevel(displacementSample, uv, 0).r;
    position.y += h * 1.5f - 1.0f;
    return position;
}
