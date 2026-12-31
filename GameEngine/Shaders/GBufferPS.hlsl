#include "General_PS.hlsli"

struct PSInput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
    float4 tangent : TANGENT;
    float3 binormal : BINORMAL;
    float3 worldPos : WORLD_POSITION;
    nointerpolation uint meshIndex : MESHINDEX;
    float4 currPos : CURR_POSITION;
    float4 prevPos : PREV_POSITION;
};

struct GBufferOutput
{
    float4 albedo : SV_Target0;
    float4 normal : SV_Target1;
    float4 roughMetalMask : SV_Target2; // Mask is used to exclude pixels from lighting calculations and just output the color(useful for lights)
    float4 worldPosDepth : SV_Target3;
    float2 velocity : SV_Target4;
    float4 diffuseAlbedo : SV_Target5;
    float4 specularAlbedo : SV_Target6;
};

struct MeshDataOffsets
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

Texture2D albedoTexture : register(t0, space1);
Texture2D normalTexture : register(t1, space1);
Texture2D metalRougnessMaskTexture : register(t2, space1);
Texture2D bindlessTextures[] : register(t0, space10);
StructuredBuffer<MeshDataOffsets> g_dataOffsets : register(t3, space11);
SamplerState gSampler : register(s0);


float3 EnvBRDFApprox2(float3 SpecularColor, float alpha, float NoV)
{
    NoV = abs(NoV);
  // [Ray Tracing Gems, Chapter 32]
    float4 X;
    X.x = 1.f;
    X.y = NoV;
    X.z = NoV * NoV;
    X.w = NoV * X.z;
    float4 Y;
    Y.x = 1.f;
    Y.y = alpha;
    Y.z = alpha * alpha;
    Y.w = alpha * Y.z;
    float2x2 M1 = float2x2(0.99044f, -1.28514f, 1.29678f, -0.755907f);
    float3x3 M2 = float3x3(1.f, 2.92338f, 59.4188f, 20.3225f, -27.0302f, 222.592f, 121.563f, 626.13f, 316.627f);
    float2x2 M3 = float2x2(0.0365463f, 3.32707, 9.0632f, -9.04756);
    float3x3 M4 = float3x3(1.f, 3.59685f, -1.36772f, 9.04401f, -16.3174f, 9.22949f, 5.56589f, 19.7886f, -20.2123f);
    float bias = dot(mul(M1, X.xy), Y.xy) * rcp(dot(mul(M2, X.xyw), Y.xyw));
    float scale = dot(mul(M3, X.xy), Y.xy) * rcp(dot(mul(M4, X.xzw), Y.xyw));
  // This is a hack for specular reflectance of 0
    bias *= saturate(SpecularColor.g * 50);

    return mad(SpecularColor, max(0, scale), max(0, bias));
}


GBufferOutput Main(PSInput input)
{
    MeshDataOffsets instance = g_dataOffsets[input.meshIndex];
    
    GBufferOutput output;
    float3 worldPos = input.worldPos;

    float4 albedo = float4(bindlessTextures[NonUniformResourceIndex(instance.albedoIndex)].Sample(gSampler, input.uv).rgb, 1.0f);
    float3 normal = float4(bindlessTextures[NonUniformResourceIndex(instance.normalIndex)].Sample(gSampler, input.uv).rgb, 1.0f).rgb;
    normal = normalize(normal * 2.0f - 1.0f);
    
    // TBN matrix
    float3 N = normalize(input.normal);
    float3 T = normalize(input.tangent.xyz);
    float sign = input.tangent.w;
    float3 B = sign * normalize(cross(N, T)); // reconstruct binormals

    float3x3 TBN = float3x3(T, B, N);

    float3 worldNormal = normalize(mul(normal, TBN));
    
    float metalness = float4(bindlessTextures[NonUniformResourceIndex(instance.metalRoughnessIndex)].Sample(gSampler, input.uv).rgb, 1.0f).b;
    float roughness = float4(bindlessTextures[NonUniformResourceIndex(instance.metalRoughnessIndex)].Sample(gSampler, input.uv).rgb, 1.0f).g;
    float depth = input.position.z;
   
    if (instance.hasTextures)
    {
        output.albedo = albedo;
        output.normal = float4(worldNormal, 1.0f);
        output.roughMetalMask = float4(roughness, metalness, 1.0f, 0.0f);

        float3 F0 = lerp(float3(0.04f, 0.04f, 0.04f), albedo.rgb, metalness);
        float NdotV = saturate(dot(worldNormal, normalize(cameraPos - worldPos)));

        output.diffuseAlbedo = float4(albedo.rgb * (1.0f - metalness), 1.0f);
        output.specularAlbedo = float4(EnvBRDFApprox2(F0, roughness * roughness, NdotV), 1.0f);
    }
    else
    {
        output.albedo = float4(1.0f, 1.0f, 1.0f, 1.0f);
        output.normal = float4(0.0f, 0.0f, 0.0f, 1.0f);
        output.roughMetalMask = float4(0.0f, 0.0f, 0.0f, 0.0f);

        output.diffuseAlbedo = float4(1.0f, 1.0f, 1.0f, 1.0f);
        output.specularAlbedo = float4(0.0f, 0.0f, 0.0f, 1.0f);
    }

    output.worldPosDepth = float4(worldPos, depth);

    float2 currNDC = input.currPos.xy / input.currPos.w;
    float2 prevNDC = input.prevPos.xy / input.prevPos.w;
    output.velocity = (currNDC - prevNDC) * float2(0.5f, -0.5f);
    
    return output;
}