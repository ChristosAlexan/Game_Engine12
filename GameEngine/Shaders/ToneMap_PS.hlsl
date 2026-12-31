#include "General_PS.hlsli"

Texture2D hdrInput : register(t7, space0);
SamplerState gSampler : register(s0);


float4 Main(float4 pos : SV_POSITION, float2 uv : TEXCOORD) : SV_TARGET
{
    const float exposure = exposureGamma.x;
    const float gamma = exposureGamma.y;
    
    float3 color = hdrInput.Load(int3(pos.xy, 0)).rgb * exposure;
    color = color / (color + 1.0f); // Reinhard
    return float4(pow(color, 1.0f / gamma), 1.0f);
}