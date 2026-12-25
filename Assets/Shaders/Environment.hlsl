#include "PBR.hlsli"

cbuffer Bake : register(b0) {
    uint size;
    uint mode;
    float rough;
    uint samples;
};
TextureCube source : register(t0);
SamplerState linearClamp : register(s0);
RWTexture2DArray<float4> cube : register(u0);
RWTexture2D<float2> lookup : register(u1);

float3 FaceNormal(uint face, float2 p)
{
    switch (face) {
        case 0: return float3(1, -p.y, -p.x);
        case 1: return float3(-1, -p.y, p.x);
        case 2: return float3(p.x, 1, p.y);
        case 3: return float3(p.x, -1, -p.y);
        case 4: return float3(p.x, -p.y, 1);
        default: return float3(-p.x, -p.y, -1);
    }
}

float Panel(float3 d, float3 axis, float2 extent)
{
    float3 z = normalize(axis);
    float3 x = normalize(cross(float3(0, 1, 0), z));
    float3 y = cross(z, x);
    float2 uv = abs(float2(dot(x, d), dot(y, d))) / max(0.0001, dot(z, d));
    float2 edge = 1 - smoothstep(extent - 0.015, extent + 0.015, uv);
    return dot(z, d) > 0 ? edge.x * edge.y : 0;
}

float3 Studio(float3 d)
{
    float3 c = lerp(float3(0.055, 0.065, 0.085), float3(0.33, 0.44, 0.63), saturate(d.y));
    c += 0.12 * saturate(-d.y);
    c += float3(8, 7.7, 7.4) * Panel(d, float3(-1, 1, -1), float2(0.48, 0.19));
    c += float3(3, 5, 9) * Panel(d, float3(1, 0.2, -0.3), float2(0.1, 0.65));
    c += float3(5, 3, 1.5) * Panel(d, float3(-1, 0.1, 0.6), float2(0.16, 0.55));
    return c;
}

float3 SampleDirection(uint i, float alpha, bool cosineWeighted)
{
    float phi = 2 * PI * float(i) / samples;
    float u = float(reversebits(i)) * 2.3283064365386963e-10;
    float z = cosineWeighted ? sqrt(1 - u) : sqrt((1 - u) / (1 + (alpha * alpha - 1) * u));
    return float3(float2(cos(phi), sin(phi)) * sqrt(saturate(1 - z * z)), z);
}

[numthreads(8, 8, 1)]
void BakeCube(uint3 id : SV_DispatchThreadID)
{
    if (any(id.xy >= size)) return;
    float3 n = normalize(FaceNormal(id.z, 2 * (id.xy + 0.5) / size - 1));
    if (mode == 0) {
        cube[id] = float4(Studio(n), 1);
        return;
    }
    if (mode == 2 && rough == 0) {
        cube[id] = source.SampleLevel(linearClamp, n, 0);
        return;
    }
    float3 up = abs(n.y) < 0.999 ? float3(0, 1, 0) : float3(0, 0, 1);
    float3 t = normalize(cross(up, n));
    float3 b = cross(n, t);
    float3 sum = 0;
    float weight = 0;
    float alpha = rough * rough;
    uint width, height;
    source.GetDimensions(width, height);
    float texelAngle = 4 * PI / (6.0 * width * height);

    [loop]
    for (uint i = 0; i < samples; ++i) {
        float3 v = SampleDirection(i, alpha, mode == 1);
        float3 h = t * v.x + b * v.y + n * v.z;
        float3 l = mode == 1 ? h : reflect(-n, h);
        float w = mode == 1 ? 1 : saturate(dot(n, l));
        float pdf = mode == 1 ? v.z / PI : GGX(v.z, alpha) * 0.25;
        float mip = max(0, -0.5 * log2(max(1e-8, samples * pdf * texelAngle)));
        sum += source.SampleLevel(linearClamp, l, mip).rgb * w;
        weight += w;
    }
    cube[id] = float4(sum / max(weight, 0.0001), 1);
}

[numthreads(8, 8, 1)]
void BakeLut(uint3 id : SV_DispatchThreadID)
{
    if (any(id.xy >= size)) return;
    float2 uv = (id.xy + 0.5) / size;
    float nv = uv.x;
    float alpha = uv.y * uv.y;
    float3 v = float3(sqrt(1 - nv * nv), 0, nv);
    float2 sum = 0;
    [loop]
    for (uint i = 0; i < samples; ++i) {
        float3 h = SampleDirection(i, alpha, false);
        float3 l = reflect(-v, h);
        if (l.z > 0) {
            float vh = saturate(dot(v, h));
            float vis = SmithG1(nv, alpha) * SmithG1(l.z, alpha) * vh / max(h.z * nv, 1e-7);
            float fc = pow(1 - vh, 5);
            sum += float2(1 - fc, fc) * vis;
        }
    }
    lookup[id.xy] = sum / samples;
}
