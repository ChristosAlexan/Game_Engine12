#include "General_VS.hlsli"

struct VSInput
{
    float3 position : POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
    float4 tangent : TANGENT;
    float3 binormal : BINORMAL;
    float4 boneWeights : BONEWEIGHTS;
    uint4 boneIndices : BONEINDICES;
};
struct PSInput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
    float4 tangent : TANGENT;
    float3 binormal : BINORMAL;
    float3 worldPos : WORLD_POSITION;
    nointerpolation uint meshDataIndex : MESHINDEX;
    float4 currPos : CURR_POSITION;
    float4 prevPos : PREV_POSITION;
};

struct SkinningDataOut
{
    float3 position;
    float padding;
    float3 normal;
    float padding1;
    float3 tangent;
    float padding2;
    float3 binormal;
    uint meshIndex;
    float3 prevPosition;
    float padding3;
};

cbuffer IndirectDrawArgs : register(b6)
{
    uint g_FirstInstance;
};

struct InstanceData
{
    float4x4 worldMatrix;
    float4x4 prevWorldMatrix;
    uint meshDataIndex;
    uint skinnedOffset;
    float2 pad;
};

StructuredBuffer<SkinningDataOut> g_skinningData : register(t1, space8);
StructuredBuffer<InstanceData> g_InstanceData : register(t0, space9);

PSInput Main(VSInput input, uint instanceID : SV_InstanceID, uint vertexID : SV_VertexID)
{
    PSInput output = (PSInput) 0;
    InstanceData instance = g_InstanceData[g_FirstInstance + instanceID];

    float3 position = input.position;
    float3 normal = input.normal;
    float3 tangent = input.tangent.xyz;
    float3 prevPosition = input.position;
    
    if (instance.skinnedOffset != 0xFFFFFFFF)
    {
        SkinningDataOut skinnedData = g_skinningData[instance.skinnedOffset + vertexID];
        position = skinnedData.position;
        normal = skinnedData.normal;
        tangent = skinnedData.tangent;
        prevPosition = skinnedData.prevPosition;
    }

    float4 worldPos = mul(instance.worldMatrix, float4(position, 1.0f));
    float4 prevWorldPos = mul(instance.prevWorldMatrix, float4(prevPosition, 1.0f));

    output.position = mul(projectionMatrix, mul(viewMatrix, worldPos));
    output.currPos = mul(viewProjNoJitterMatrix, worldPos);
    output.prevPos = mul(prevViewProjMatrix, prevWorldPos);

    output.worldPos = worldPos.xyz;
    output.normal = normalize(mul(instance.worldMatrix, float4(normal, 0.0f))).xyz;
    output.tangent = float4(normalize(mul(instance.worldMatrix, float4(tangent, 0.0f)).xyz), input.tangent.w);
    output.meshDataIndex = instance.meshDataIndex;
    output.uv = input.uv;

    return output;
}