#include "LightsData.hlsli"
#include "Math_Helpers.hlsli"

typedef BuiltInTriangleIntersectionAttributes MyAttributes;
struct [raypayload] RayPayload
{
    float4 color : read(caller, closesthit, miss) : write(caller, closesthit, miss);
    float3 normal : read(caller) : write(caller, closesthit, miss);
    float hitT : read(caller) : write(caller, closesthit, miss);
};

cbuffer CB_Shader_Camera : register(b0)
{
    float3 cameraPos;
    float padding1;
};

cbuffer CB_RT_MeshData : register(b5, space0)
{
    uint totalVertices;
    uint totalIndices;
    uint totalEntities;

};

struct RTVertexData
{
    float3 position;
    float padding1;
    float2 uv;
    float2 padding2;
};

struct RTIndexData
{
    uint indices;
    float3 padding;
};


struct RTMeshDataOffsets
{
    uint vertexOffset;
    uint indexOffset;
    uint albedoIndex;
    uint normalIndex;
    uint metalRoughnessIndex;
    uint hasTextures;
    uint hasAnimation;
    uint padding;
};

cbuffer CB_RT_Reflections : register(b6, space1)
{
    uint frameIndex;
    float reflections_padding1;
    float reflections_padding2;
    float reflections_padding3;
};

Texture2D albedoTexture : register(t0, space0);
Texture2D normalTexture : register(t1, space0);
Texture2D roughMetalMaskTexture : register(t2, space0);
Texture2D worldPosDepthTexture : register(t3, space0);
RWTexture2D<float4> gReflectionOutput : register(u0, space5);
Texture2D bindlessTextures[] : register(t0, space10);
StructuredBuffer<RTVertexData> g_vertexData : register(t1, space11);
StructuredBuffer<RTIndexData> g_indexData : register(t2, space11);
StructuredBuffer<RTMeshDataOffsets> g_dataOffsets : register(t3, space11);
RWTexture2D<float> gHitDistance : register(u1, space5);
StructuredBuffer<GPULight> g_Lights : register(t0, space2);

SamplerState gSampler : register(s0);
RaytracingAccelerationStructure SceneBVH : register(t0, space6);

float RandFloat(inout uint state)
{
    state = state * 747796405u + 2891336453u;
    uint w = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (((w >> 22u) ^ w) >> 8) * (1.0f / 16777216.0f);
}

float3 SampleGGXHalfVector(float2 xi, float3 N, float roughness)
{
    float a = roughness * roughness;
    float phi = 6.28318530718f * xi.x;
    float cosT = sqrt((1.0f - xi.y) / (1.0f + (a * a - 1.0f) * xi.y));
    float sinT = sqrt(max(0.0f, 1.0f - cosT * cosT));

    float3 up = abs(N.z) < 0.999f ? float3(0, 0, 1) : float3(1, 0, 0);
    float3 T = normalize(cross(up, N));
    float3 B = cross(N, T);
    return normalize(T * (sinT * cos(phi)) + B * (sinT * sin(phi)) + N * cosT);
}

float TraceShadow(float3 origin, float3 dir, float maxDist)
{
    RayDesc ray;
    ray.Origin = origin;
    ray.Direction = dir;
    ray.TMin = 0.001f;
    ray.TMax = maxDist;

    RayPayload shadow;
    shadow.color = float4(0, 0, 0, 0);
    shadow.hitT = 0.0f;

    TraceRay(SceneBVH, RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH | RAY_FLAG_SKIP_CLOSEST_HIT_SHADER, ~0, 0, 1, 0, ray, shadow);

    return shadow.hitT > 0.0f ? 1.0f : 0.0f;
}

float3 ShadeHit(float3 P, float3 N, float3 albedo)
{
    float3 result = albedo * 0.05f;

    for (uint i = 0; i < totalLights; ++i)
    {
        GPULight light = g_Lights[i];
        if (light.strength <= 0.0f)
            continue;

        float3 L;
        float dist = 10000.0f;
        float att = 1.0f;

        if (light.lighType == 0) // directional
        {
            L = normalize(-light.direction.xyz);
        }
        else // point or spot
        {
            float3 toLight = light.position - P;
            float distSq = dot(toLight, toLight);
            if (distSq > light.radius * light.radius)
                continue;

            dist = sqrt(distSq);
            L = toLight / dist;

            float rFade = max(0.0f, light.radius - light.cutoff);
            att = (1.0f - smoothstep(rFade * rFade, light.radius * light.radius, distSq)) / distSq;

            if (light.lighType == 1) // spot cone
            {
                float3 forward = RotateVectorByQuaternion(float3(0, 0, 1), normalize(light.direction));
                float outer = light.cutoff / 3.0f;
                att *= saturate((dot(L, -forward) - outer) / (light.cutoff - outer));
            }
        }

        float NdotL = dot(N, L);
        if (NdotL <= 0.0f || att <= 0.0f)
            continue;

        float visibility = TraceShadow(P + N * 0.001f, L, dist - 0.001f);
        result += albedo / 3.14159265f * light.color * light.strength * att * NdotL * visibility;
    }
    return result;
}

[shader("raygeneration")]
void MyRaygenShader()
{
    uint2 launchIndex = DispatchRaysIndex().xy;

    float roughness = roughMetalMaskTexture.Load(int3(launchIndex, 0)).r;
    float3 rawNormal = normalTexture.Load(int3(launchIndex, 0)).xyz;
    
    if (roughness > 0.9f || dot(rawNormal, rawNormal) < 0.01f)
    {
        gReflectionOutput[launchIndex] = float4(0.0f, 0.0f, 0.0f, 0.0f);
        gHitDistance[launchIndex] = 0.0f;
        return;
    }

    float3 worldPos = worldPosDepthTexture.Load(int3(launchIndex, 0)).xyz;
    float3 normal = normalize(rawNormal);
    float3 V = normalize(cameraPos - worldPos);

    // new random numbers every frame
    uint seed = launchIndex.x + launchIndex.y * DispatchRaysDimensions().x;
    RandFloat(seed);
    seed += frameIndex * 1973u;
    float2 xi;
    xi.x = RandFloat(seed);
    xi.y = RandFloat(seed);

    float3 H = SampleGGXHalfVector(xi, normal, roughness);
    float3 R = reflect(-V, H);
    if (dot(R, normal) <= 0.0f)
        R = reflect(-V, normal);

    RayDesc ray;
    ray.Origin = worldPos + normal * 0.001f;
    ray.Direction = normalize(R);
    ray.TMin = 0.001f;
    ray.TMax = 1000;

    RayPayload rayPayload;
    rayPayload.color = float4(0, 0, 0, 1);
    rayPayload.normal = float3(0.0f, 0.0f, 0.0f);
    rayPayload.hitT = 10000.0f;

    TraceRay(SceneBVH, RAY_FLAG_NONE, ~0, 0, 1, 0, ray, rayPayload);

    gReflectionOutput[launchIndex] = rayPayload.color;
    gHitDistance[launchIndex] = rayPayload.hitT;
    
    float4 color = float4(0, 0, 0, 0);
    if (rayPayload.hitT < 10000.0f)
    {
        float3 P = ray.Origin + ray.Direction * rayPayload.hitT;
        color = float4(ShadeHit(P, rayPayload.normal, rayPayload.color), 1.0f);
    }
    gReflectionOutput[launchIndex] = color;
    gHitDistance[launchIndex] = rayPayload.hitT;
}

[shader("closesthit")]
void MyClosestHitShader(inout RayPayload payload, in BuiltInTriangleIntersectionAttributes attr)
{
    RTMeshDataOffsets instance = g_dataOffsets[InstanceID()];
    uint indexAddress = (PrimitiveIndex() * 3) + instance.indexOffset;

    uint i0 = g_indexData[indexAddress + 0].indices;
    uint i1 = g_indexData[indexAddress + 1].indices;
    uint i2 = g_indexData[indexAddress + 2].indices;

    RTVertexData v0 = g_vertexData[i0 + instance.vertexOffset];
    RTVertexData v1 = g_vertexData[i1 + instance.vertexOffset];
    RTVertexData v2 = g_vertexData[i2 + instance.vertexOffset];

    float u = attr.barycentrics.x;
    float v = attr.barycentrics.y;
    float2 uv = v0.uv * (1.0f - u - v) + v1.uv * u + v2.uv * v;

    float3 albedo = bindlessTextures[NonUniformResourceIndex(instance.albedoIndex)].SampleLevel(gSampler, uv, 0).rgb;

    float3 N = cross(v1.position - v0.position, v2.position - v0.position);
    N = normalize(mul(N, (float3x3) WorldToObject3x4()));
    if (dot(N, WorldRayDirection()) > 0.0f)
        N = -N;

    payload.color = float4(albedo, 1.0f);
    payload.normal = N;
    payload.hitT = RayTCurrent();
}

[shader("miss")]
void MyMissShader(inout RayPayload payload)
{
    payload.color = float4(0.0f, 0.0f, 0.0f, 0.0f);
    payload.normal = float3(0.0f, 0.0f, 0.0f);
    payload.hitT = 10000.0f;
}