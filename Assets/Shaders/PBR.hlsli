static const float PI = 3.14159265;

float3 FresnelSchlick(float cosine, float3 f0)
{
    return f0 + (1 - f0) * pow(1 - saturate(cosine), 5);
}

float GGX(float nh, float alpha)
{
    float a2 = alpha * alpha;
    float d = nh * nh * (a2 - 1) + 1;
    return a2 / max(PI * d * d, 1e-12);
}

float SmithG1(float cosine, float alpha)
{
    float a2 = alpha * alpha;
    return 2 * cosine / max(cosine + sqrt(a2 + (1 - a2) * cosine * cosine), 1e-6);
}

struct Surface {
    float3 color;
    float3 f0;
    float3 n;
    float3 v;
    float nv;
    float metal;
    float rough;
};

float3 CookTorrance(Surface s, float3 l)
{
    float nl = saturate(dot(s.n, l));
    if (nl <= 0) return 0;
    float3 h = normalize(l + s.v);
    float alpha = s.rough * s.rough;
    float d = GGX(saturate(dot(s.n, h)), alpha);
    float g = SmithG1(s.nv, alpha) * SmithG1(nl, alpha);
    float3 f = FresnelSchlick(dot(h, s.v), s.f0);
    float3 diffuse = (1 - f) * (1 - s.metal) * s.color / PI;
    return nl * (diffuse + d * g * f / max(4 * s.nv * nl, 1e-6));
}

float Attenuation(float distanceSq, float radius)
{
    float x = distanceSq / max(radius * radius, 1e-6);
    float fade = saturate(1 - x * x);
    return fade * fade / max(distanceSq, 0.01);
}
