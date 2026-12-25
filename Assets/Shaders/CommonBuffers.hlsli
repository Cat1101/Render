struct DirLight {
    float3 dir;
    float intensity;
    float3 color;
    float pad;
};

struct PointLight {
    float3 pos;
    float range;
    float3 color;
    float intensity;
};

struct SpotLight {
    float3 pos;
    float range;
    float3 color;
    float intensity;
    float3 dir;
    float innerCos;
    float outerCos;
    float3 pad;
};

cbuffer FrameCB : register(b0)
{
    DirLight dirLight;
    float2 pointDepth;
    uint pointLightCount;
    uint shadows;
    float4x4 lightMatrix;
    float time;
    float deltaTime;
    uint spotLightCount;
    float iblStrength;
};

cbuffer ViewCB : register(b1)
{
    float4x4 cameraMatrix;
    float3 viewDir;
    float viewPadding;
    float3 cameraPosition;
    float positionPadding;
};

cbuffer ObjectCB : register(b2)
{
    float4x4 modelMatrix;
    uint receivesShadow;
    float3 objectPadding;
};

cbuffer MaterialCB : register(b3)
{
    float3 baseColor;
    float opacity;
    float3 emissive;
    float emissiveStrength;
    float metallic;
    float roughness;
    float ao;
    float normalStrength;
    uint maps;
    float3 materialPadding;
};

cbuffer PassCB : register(b4)
{
    float exposure;
    uint toneMap;
    uint showDepth;
    uint passPadding;
};

StructuredBuffer<PointLight> pointLights : register(t9);
StructuredBuffer<SpotLight> spotLights : register(t10);

cbuffer TileCB : register(b5)
{
    float4x4 tileView;
    float4x4 inverseProjection;
    uint2 viewportSize;
    uint tileColumns;
    uint sampleCount;
    uint tileCapacity;
    uint tileSize;
    uint useTiles;
    uint tilePadding;
};
