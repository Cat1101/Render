#include "CommonBuffers.hlsli"
#include "PBR.hlsli"

Texture2D baseMap : register(t0);
Texture2D normalMap : register(t1);
Texture2D ormMap : register(t2);
Texture2D emissionMap : register(t3);
TextureCube irradiance : register(t4);
TextureCube prefiltered : register(t5);
Texture2D brdfLut : register(t6);
Texture2D metalMap : register(t14);
Texture2D roughMap : register(t15);
Texture2D aoMap : register(t16);
Texture2D opacityMap : register(t17);

StructuredBuffer<uint2> lightGrid : register(t11);
StructuredBuffer<uint> lightIndices : register(t12);

SamplerState materialSampler : register(s0);
SamplerState environmentSampler : register(s4);

Texture2D<float> sunDepth : register(t7);
TextureCube<float> cubeDepth : register(t8);
SamplerComparisonState shadowSampler : register(s7);

struct LitVertex
{
    float4 vCameraPosition : SV_POSITION;
    float4 vLightSpacePosition : LIGHTPOSITION;
    float3 vPosition : POSITION;
    float2 vTexCoord : TEXCOORD;
    float3 viewDir : VIEWDIR;
    float3x3 tbn : TBN;
};

float SunVisibility(float4 lightSpace)
{
    if (lightSpace.w <= 0.0f)
        return 1.0f;

    float3 ndc = lightSpace.xyz / lightSpace.w;
    float2 uv = ndc.xy * float2(0.5f, -0.5f) + 0.5f;
    if (any(uv < 0.0f) || any(uv > 1.0f) || ndc.z <= 0.0f || ndc.z >= 1.0f)
        return 1.0f;

    uint width, height;
    sunDepth.GetDimensions(width, height);
    float2 texel = 1.0f / float2(width, height);
    float visibility = 0.0f;
    [unroll]
    for (int y = -1; y <= 1; ++y)
    {
        [unroll]
        for (int x = -1; x <= 1; ++x)
        {
            float2 sampleUV = uv + float2(x, y) * texel;
            visibility += sunDepth.SampleCmpLevelZero(shadowSampler, sampleUV, ndc.z - 0.00015f);
        }
    }
    return visibility / 9.0f;
}

float PointVisibility(float3 fromLight)
{
    // Each face stores projected Z along its major axis, not radial distance.
    float3 axes = abs(fromLight);
    float z = max(axes.x, max(axes.y, axes.z));
    float depth = pointDepth.x + pointDepth.y / max(z, 0.00001f);
    if (depth <= 0.0f || depth >= 1.0f)
        return 1.0f;

    return cubeDepth.SampleCmpLevelZero(shadowSampler, fromLight, depth - 0.00001f);
}

float3 Ambient(Surface s)
{
    float3 f = s.f0 + (max(1 - s.rough, s.f0) - s.f0) * pow(1 - s.nv, 5);
    float3 diffuse = (1 - f) * (1 - s.metal) * s.color;
    // The cosine-weighted convolution already includes division by pi.
    diffuse *= irradiance.SampleLevel(environmentSampler, s.n, 0).rgb;
    float3 r = reflect(-s.v, s.n);
    uint size, height, levels;
    prefiltered.GetDimensions(0, size, height, levels);
    float3 specular = prefiltered.SampleLevel(environmentSampler, r, s.rough * (levels - 1)).rgb;
    float2 split = brdfLut.SampleLevel(environmentSampler, float2(s.nv, s.rough), 0).rg;
    return diffuse + specular * (s.f0 * split.x + split.y);
}

float3 Direct(Surface s, LitVertex input)
{
    bool shadowed = shadows && receivesShadow;
    float visibility = shadowed ? SunVisibility(input.vLightSpacePosition) : 1;
    float3 light = CookTorrance(s, -dirLight.dir) * dirLight.color * dirLight.intensity * visibility;

    uint total = pointLightCount + spotLightCount;
    uint2 list = 0;
    if (useTiles) {
        uint2 tile = uint2(input.vCameraPosition.xy) / tileSize;
        list = lightGrid[tile.y * tileColumns + tile.x];
    }
    bool tiled = useTiles && list.y <= tileCapacity;
    uint count = tiled ? list.y : total;
    [loop]
    for (uint k = 0; k < count; ++k) {
        uint i = k;
        [branch] if (tiled) i = lightIndices[list.x + k];
        if (i < pointLightCount) {
            PointLight source = pointLights[i];
            float3 delta = source.pos - input.vPosition;
            float d2 = dot(delta, delta);
            if (d2 >= source.range * source.range) continue;
            float3 l = delta * rsqrt(max(d2, 1e-8));
            float visible = shadowed && i == 0 ? PointVisibility(-delta) : 1;
            light += CookTorrance(s, l) * source.color * source.intensity * Attenuation(d2, source.range) * visible;
        } else {
            SpotLight spot = spotLights[i - pointLightCount];
            float3 delta = spot.pos - input.vPosition;
            float d2 = dot(delta, delta);
            if (d2 >= spot.range * spot.range) continue;
            float3 l = delta * rsqrt(max(d2, 1e-8));
            float cone = smoothstep(spot.outerCos, spot.innerCos, dot(-l, spot.dir));
            light += CookTorrance(s, l) * spot.color * spot.intensity * Attenuation(d2, spot.range) * cone;
        }
    }
    return light;
}

bool Has(uint slot) { return (maps & (1u << slot)) != 0; }

float4 PShader(LitVertex input) : SV_TARGET
{
    float2 uv = input.vTexCoord;
    float4 base = float4(baseColor, opacity);
    if (Has(0)) base *= baseMap.Sample(materialSampler, uv);
    if (Has(17)) base.a *= opacityMap.Sample(materialSampler, uv).r;

    float3 orm = float3(ao, roughness, metallic);
    if (Has(2)) orm = ormMap.Sample(materialSampler, uv).rgb;
    if (Has(14)) orm.b = metalMap.Sample(materialSampler, uv).r;
    if (Has(15)) orm.g = roughMap.Sample(materialSampler, uv).r;
    if (Has(16)) orm.r = aoMap.Sample(materialSampler, uv).r;

    float3 tangentNormal = float3(0, 0, 1);
    if (Has(1)) tangentNormal = normalMap.Sample(materialSampler, uv).xyz * 2 - 1;
    tangentNormal.xy *= normalStrength;

    Surface s;
    s.n = normalize(mul(tangentNormal, input.tbn));
    s.v = normalize(cameraPosition - input.vPosition);
    s.nv = clamp(dot(s.n, s.v), 0.0001, 1);
    s.color = saturate(base.rgb);
    s.metal = saturate(orm.b);
    s.rough = clamp(orm.g, 0.045, 1);
    s.f0 = lerp(0.04, s.color, s.metal);
    float3 emission = emissive;
    if (Has(3)) emission += emissionMap.Sample(materialSampler, uv).rgb;
    float3 color = Direct(s, input) + iblStrength * saturate(orm.r) * Ambient(s);
    return float4(color + emission * emissiveStrength, saturate(base.a));
}
