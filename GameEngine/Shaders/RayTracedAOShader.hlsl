#include "LightsData.hlsli"
#include "Math_Helpers.hlsli"

typedef BuiltInTriangleIntersectionAttributes MyAttributes;
struct [raypayload] RayPayload
{
    float4 color : read(caller, closesthit, miss) : write(caller, closesthit, miss);
};

struct Attributes
{
    float2 barycentric;
};

cbuffer AOConstants : register(b5, space1)
{
    float AORadius;
    float NormalBias;
    uint OutputSlice;
    int SampleCount;
    uint frameIndex;
    uint padding1;
    uint padding2;
};

Texture2D albedoTexture : register(t0, space0);
Texture2D normalTexture : register(t1, space0);
Texture2D roughMetalMaskTexture : register(t2, space0);
Texture2D worldPosDepthTexture : register(t3, space0);
RWTexture2DArray<float> gAOOutput : register(u0, space5);
RaytracingAccelerationStructure SceneBVH : register(t0, space6);

float Hash12(float2 p)
{
    float3 p3 = frac(float3(p.xyx) * 0.1031f);
    p3 += dot(p3, p3.yzx + 33.33f);
    return frac((p3.x + p3.y) * p3.z);
}

void BuildONB(float3 n, out float3 t, out float3 b)
{
    float3 up = abs(n.z) < 0.999f ? float3(0.0f, 0.0f, 1.0f) : float3(1.0f, 0.0f, 0.0f);
    t = normalize(cross(up, n));
    b = cross(n, t);
}

uint Rand(inout uint state)
{
    state = state * 747796405u + 2891336453u;
    uint w = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (w >> 22u) ^ w;
}

float RandFloat(inout uint state)
{
    return (Rand(state) >> 8) * (1.0f / 16777216.0f);
}

float3 CosineSampleHemisphere(float3 N, float2 u)
{
    float r = sqrt(u.x);
    float phi = 6.2831853f * u.y;
    float3 up = abs(N.z) < 0.999f ? float3(0, 0, 1) : float3(1, 0, 0);
    float3 T = normalize(cross(up, N));
    float3 B = cross(N, T);
    return normalize(T * (r * cos(phi)) + B * (r * sin(phi)) + N * sqrt(1.0f - u.x));
}

[shader("raygeneration")]
void MyRaygenShader()
{
    uint2 pixel = DispatchRaysIndex().xy;

    float3 worldPos = worldPosDepthTexture.Load(int3(pixel, 0)).xyz;
    float3 rawNormal = normalTexture.Load(int3(pixel, 0)).xyz;

    // sky and lights have a zero normal: normalizing it gives NaN
    if (dot(rawNormal, rawNormal) < 0.01f)
    {
        gAOOutput[uint3(pixel, OutputSlice)] = 1.0f;
        return;
    }
    float3 normal = normalize(rawNormal);

    uint seed = pixel.x + pixel.y * DispatchRaysDimensions().x;
    RandFloat(seed); // scramble the pixel index
    seed += frameIndex * 1973u;
    
    float visibility = 0.0f;

    for (uint i = 0; i < SampleCount; ++i)
    {
        float rnd0 = RandFloat(seed);
        float rnd1 = RandFloat(seed);

        float3 localDir = CosineSampleHemisphere(normal, float2(rnd0, rnd1));

        float3 tangent;
        float3 bitangent;
        BuildONB(normal, tangent, bitangent);

        float3 rayDir = normalize(localDir.x * tangent + localDir.y * bitangent + localDir.z * normal
    );

        RayDesc ray;
        ray.Origin = worldPos + normal * NormalBias;
        ray.Direction = rayDir;
        ray.TMin = 0.001f;
        ray.TMax = AORadius;

        RayPayload payload;
        payload.color = float4(1.0f, 1.0f, 1.0f, 1.0f);

        TraceRay(
        SceneBVH,
        RAY_FLAG_NONE,
        0xFF,
        0,
        1,
        0,
        ray,
        payload
    );

        visibility += payload.color.r;
    }

    float ao = visibility / max(1.0f, (float) SampleCount);
    gAOOutput[uint3(pixel, OutputSlice)] = ao;
}

[shader("closesthit")]
void MyClosestHitShader(inout RayPayload payload, in MyAttributes attr)
{
    float v = saturate(RayTCurrent() / AORadius);
    payload.color = float4(v, v, v, 1.0f);
}

[shader("miss")]
void MyMissShader(inout RayPayload payload)
{
    payload.color = float4(1, 1, 1, 1);
}