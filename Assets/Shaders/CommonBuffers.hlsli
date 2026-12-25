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


cbuffer FrameCB : register(b0)
{
    DirLight dirLight;
    PointLight pointLights[4];
    SpotLight spotLights[4];
    float2 pointDepth;
    uint pointLightCount;
    uint shadows;
    float4x4 lightMatrix;
    float time;
    float deltaTime;
    float2 framePadding;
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
    float4 tint;
};

cbuffer PassCB : register(b4)
{
    float exposure;
    uint toneMap;
    uint showDepth;
    uint passPadding;
};
