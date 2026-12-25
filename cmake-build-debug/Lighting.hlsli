struct DirLight{
    float3 dir;

    float3 ambient;
    float3 diffuse;
    float3 specular;
};

struct PointLight{
    float3 pos;

    float attenuationLinC;
    float attenuationExpC;

    float3 ambient;
    float3 diffuse;
    float3 specular;
};

struct SpotLight{
    float3 pos;
    float3 dir;

    float innerConeAngle;
    float outerConeAngle;

    float3 ambient;
    float3 diffuse;
    float3 specular;
};


cbuffer cbPerObject : register(b0)
{
    float4x4 cameraMatrix;
    float4x4 modelMatrix;
    float4x4 lightMatrix;
    float3 viewDir;
    float padding;
};

cbuffer lights : register(b1)
{
    DirLight dirLight;
    PointLight pointLights[4];
    SpotLight spotLights[4];
    float2 pointDepth;
    uint pointLightCount;
    float paddingLights;
}

Texture2D albedo : register(t0);
SamplerState albedoSample : register(s0);
Texture2D normal : register(t1);
SamplerState normalSample : register(s1);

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

float3 DirectLight(float3 n, float3 toEye, float3 toLight, float3 diffuse, float3 specular)
{
    float cosine = saturate(dot(n, toLight));
    float highlight = pow(saturate(dot(toEye, reflect(-toLight, n))), 32.0f);
    return cosine > 0.0f ? diffuse * cosine + specular * highlight : 0.0f;
}

float4 PShader(LitVertex input) : SV_TARGET
{
    float3 tangentNormal = normal.Sample(normalSample, input.vTexCoord).xyz * 2.0f - 1.0f;
    float3 n = normalize(mul(tangentNormal, input.tbn));
    float3 light = dirLight.ambient;
    light += SunVisibility(input.vLightSpacePosition)
           * DirectLight(n, input.viewDir, -dirLight.dir, dirLight.diffuse, dirLight.specular);

    for (uint i = 0; i < pointLightCount; ++i)
    {
        PointLight source = pointLights[i];
        float3 delta = source.pos - input.vPosition;
        float d = max(length(delta), 0.00001f);
        float attenuation = 1.0f / (1.0f + d * source.attenuationLinC + d * d * source.attenuationExpC);
        // The scene allocates a shadow cube for the first point light.
        float visibility = i == 0 ? PointVisibility(-delta) : 1.0f;
        float3 direct = DirectLight(n, input.viewDir, delta / d, source.diffuse, source.specular);
        light += attenuation * (source.ambient + visibility * direct);
    }

    // Diffuse textures are sampled as sRGB. The swap chain expects encoded RGB.
    float3 linearColor = saturate(albedo.Sample(albedoSample, input.vTexCoord).rgb * light);
    float3 srgb = linearColor <= 0.0031308f
        ? 12.92f * linearColor
        : 1.055f * pow(linearColor, 1.0f / 2.4f) - 0.055f;
    return float4(srgb, 1.0f);
}
