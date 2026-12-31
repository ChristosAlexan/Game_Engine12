#include "General_PS.hlsli"
#include "LightsData.hlsli"
#include "Math_Helpers.hlsli"

struct PSInput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
};

float3 ReinhardToneMapping(float3 color, float exposure)
{
    color *= exposure;

    //Reinhard
    return color / (color + 1.0);
}

float3 fresnelSchlick(float cosTheta, float3 F0);
float3 fresnelSchlickRoughness(float cosTheta, float3 F0, float roughness);
float DistributionGGX(float3 N, float3 H, float roughness);
float GeometrySchlickGGX(float NdotV, float roughness);
float GeometrySmith(float3 N, float3 V, float3 L, float roughness);

float3 PointLight(float3 albedo, float3 normal, float metallic, float roughness, float3 worldPos, float3 F0, uint index);
float3 SpotLight(float3 albedo, float3 normal, float metallic, float roughness, float3 worldPos, float3 F0, uint index);
float3 dirLight(float3 albedo, float3 normal, float metallic, float roughness, float3 worldPos, float3 F0, uint index);

float3 BlinnPhongPointLight(float3 albedo, float3 normal, float3 worldPos, uint index);

float BlurShadowBilateral(uint lightIndex, float2 uv, int range, float3 centerWorldPos, float3 centerNormal);

float BlurAOBilateral(float2 uv, int range, float3 centerWorldPos, float3 centerNormal);

Texture2D albedoTexture : register(t0, space0);
Texture2D normalTexture : register(t1, space0);
Texture2D roughMetalMaskTexture : register(t2, space0);
Texture2D worldPosDepthTexture : register(t3, space0);
Texture2D velocityVectorTexture : register(t4, space0);
TextureCube prefilterTexture : register(t0, space4);
TextureCube irradianceTexture : register(t1, space4);
Texture2D brdfTexture : register(t2, space4);
Texture2DArray<float> raytracedShadowTexture : register(t3, space4);
Texture2D<float4> raytracedReflectionsTexture : register(t4, space4);
Texture2D<float4> raytracedAOTexture : register(t5, space4);
Texture2D bindlessTextures[] : register(t0, space10);

// space2: Lights
StructuredBuffer<GPULight> g_Lights : register(t0, space2);
StructuredBuffer<GPUShadows> g_Shadows : register(t1, space2);

SamplerState gSampler : register(s0);

float4 Main(PSInput input) : SV_TARGET
{
    const float MAX_REF_LOD = 5.0f;
    const float exposure = exposureGamma.x;
    const float gamma = exposureGamma.y;
    float3 ambientStrength = ambientColor;
    
    float4 albedo = albedoTexture.Sample(gSampler, input.uv).rgba;
    
    float mask = roughMetalMaskTexture.Sample(gSampler, input.uv).b;

    if(mask == 0.0f)
        return float4(albedo.rgb, 1.0f);
    
    float3 normal = normalTexture.Sample(gSampler, input.uv).xyz;
    float3 worldPos = worldPosDepthTexture.Sample(gSampler, input.uv).xyz;
    float metalness = roughMetalMaskTexture.Sample(gSampler, input.uv).g;
    float roughness = roughMetalMaskTexture.Sample(gSampler, input.uv).r;
    float depth = worldPosDepthTexture.Sample(gSampler, input.uv).w; // w is depth
    float2 velocity = velocityVectorTexture.Sample(gSampler, input.uv).xy;
    
    float3 V = normalize(cameraPos.xyz - worldPos.xyz);
    
    float3 F0 = float3(0.04f, 0.04f, 0.04f);
    F0 = lerp(F0, albedo.rgb, metalness);
    float3 Lo = float3(0, 0, 0);
   
    for (uint i = 0; i < totalLights; ++i)
    {
        float3 lightDir = g_Lights[i].position - worldPos;
        float distSq = dot(lightDir, lightDir);

         // Cull lights
        float rCull = g_Lights[i].radius;
        float rFade = max(0.0f, rCull - g_Lights[i].cutoff);
        
        if (g_Lights[i].lighType != 0)
        {
            if (g_Lights[i].strength <= 0.0f || distSq > rCull * rCull)
                continue;
        }
        else
        {
            if (g_Lights[i].strength <= 0.0f)
                continue;
        }
        
        float baseAtt = rcp(distSq);
        float fade = 1.0f - smoothstep(rFade * rFade, rCull * rCull, distSq);
        float att = baseAtt * fade;
        
        
        float shadow = BlurShadowBilateral(i, input.uv, 2, worldPos, normal);

        switch (g_Lights[i].lighType)
        {
            case 0: // Directional
            {
                    Lo += dirLight(albedo.rgb, normal, metalness, roughness, worldPos, F0, i) * shadow;
                    break;
            }
            case 1: // Spot
            {
                    Lo += SpotLight(albedo.rgb, normal, metalness, roughness, worldPos, F0, i) * att * shadow;
                    break;
            }
            case 2: // Point
            {
                    Lo += PointLight(albedo.rgb, normal, metalness, roughness, worldPos, F0, i) * att * shadow;
                    break;
            }
        }
    }
    float3 F = fresnelSchlickRoughness(max(dot(normal, V), 0.0f), F0, roughness);
    float3 kS = F;
    float3 kD = 1.0f - kS;
    kD *= 1.0 - metalness;
    float3 irradiance = irradianceTexture.Sample(gSampler, normal.rgb).rgb;
    float3 diffuse = irradiance * albedo.rgb;
    
    float3 R = reflect(-V, normal);
    float3 prefilteredColor = prefilterTexture.SampleLevel(gSampler, R, roughness * MAX_REF_LOD).rgb;
    float2 brdf = brdfTexture.Sample(gSampler, float2(max(dot(normal, V), 0.0), roughness)).rg;

    float4 rtReflections = raytracedReflectionsTexture.Sample(gSampler, input.uv);
    float rtAO = BlurAOBilateral(input.uv, 2, worldPos, normal);
    float3 finalReflections = float3(0.0f,0.0f,0.0f);
    
    finalReflections = lerp(prefilteredColor, rtReflections.rgb, rtReflections.a);

    
    float3 specular = finalReflections * (F * brdf.x + brdf.y);
    
    float3 ambient = (kD * diffuse + specular) * ambientStrength;
    float3 color = ambient + Lo;
    color *= rtAO;
    //color = ReinhardToneMapping(color, exposure);
    //color = pow(color, 1.0f / gamma);
    
    return float4(color, 1.0);
}

float3 fresnelSchlick(float cosTheta, float3 F0)
{
    return F0 + (1.0f - F0) * pow(clamp(1.0f - cosTheta, 0.0, 1.0), 5.0f);
}

float3 fresnelSchlickRoughness(float cosTheta, float3 F0, float roughness)
{
    return F0 + (max(float3(1.0f - roughness, 1.0f - roughness, 1.0f - roughness), F0) - F0) * pow(clamp(1.0f - cosTheta, 0.0f, 1.0f), 5.0f);
}

float DistributionGGX(float3 N, float3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0f);
    float NdotH2 = NdotH * NdotH;
    
    float nom = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    
    denom = PI * denom * denom;
    return nom / denom;
}

float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = (roughness + 1.0f);
    float k = (r * r) / 8.0f;
    
    float nom = NdotV;
    float denom = NdotV * (1.0f - k) + k;
    
    return nom / denom;
}

float GeometrySmith(float3 N, float3 V, float3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);
    
    return ggx1 * ggx2;
}

float3 PointLight(float3 albedo, float3 normal, float metallic, float roughness, float3 worldPos, float3 F0, uint index)
{
    float3 V = normalize(cameraPos.xyz - worldPos);
    float3 L = normalize(g_Lights[index].position - worldPos);
    float3 H = normalize(V + L);

    float distance = length(g_Lights[index].position - worldPos);
    float attenuation = 1.0f / (distance * distance);
    float3 radiance = g_Lights[index].color * attenuation * g_Lights[index].strength;

    float NDF = DistributionGGX(normal, H, roughness);
    float G = GeometrySmith(normal, V, L, roughness);
    float3 F = fresnelSchlick(max(dot(H, V), 0.0f), F0);

    float3 nominator = NDF * G * F;
    float denominator = 4.0f * max(dot(normal, V), 0.0f) * max(dot(normal, L), 0.0f) + 0.001;
    float3 specular = nominator / denominator;

    float3 kS = F;
    float3 kD = float3(1.0f, 1.0f, 1.0f) - kS;
    kD *= 1.0f - metallic;

    float NdotL = max(dot(normal, L), 0.0f);
    
    return (kD * albedo / PI + specular) * radiance * NdotL;

}

float3 SpotLight(float3 albedo, float3 normal, float metallic, float roughness, float3 worldPos,float3 F0, uint index)
{
    float3 V = normalize(cameraPos.xyz - worldPos.xyz);
    
    float4 q = normalize(g_Lights[index].direction);
    float3 forward = RotateVectorByQuaternion(float3(0, 0, 1), q);
    float3 L = normalize(g_Lights[index].position - worldPos).xyz;
    float theta = dot(L, normalize(-forward));
    float outerCutOff = g_Lights[index].cutoff / 3.0f;
    float epsilon = g_Lights[index].cutoff - outerCutOff;
    float intensity = clamp((theta - outerCutOff) / epsilon, 0.0f, 1.0f);
    float3 H = normalize(V + L);
    float distance = length(g_Lights[index].position - worldPos.xyz);
    float attenuation = 1.0f / (distance * distance) * intensity;
    float3 radiance = g_Lights[index].color.xyz * attenuation * g_Lights[index].strength;
    
    float NDF = DistributionGGX(normal, H, roughness);
    float G = GeometrySmith(normal, V, L, roughness);
    float3 F = fresnelSchlick(max(dot(H, V), 0.0f), F0);
        
    float3 nominator = NDF * G * F;
    float denominator = 4 * max(dot(normal, V), 0.0f) * max(dot(normal, L), 0.0f) + 0.001;
    float3 specular = (nominator / denominator);
        
    float3 kS = F;
    float3 kD = float3(1.0f, 1.0f, 1.0f) - kS;
    kD *= 1.0f - metallic;
    
    float NdotL = max(dot(normal, L), 0.0f);
    
    return (kD * albedo / PI + specular) * radiance * NdotL;
}

float3 dirLight(float3 albedo, float3 normal, float metallic, float roughness, float3 worldPos, float3 F0, uint index)
{
    float3 V = normalize(cameraPos.xyz - worldPos.xyz);
    
    float3 L = normalize(-g_Lights[index].direction.xyz);
  
    float3 H = normalize(V + L);
        
    float3 radiance = g_Lights[index].color.xyz * g_Lights[index].strength;

        
    float NDF = DistributionGGX(normal, H, roughness);
    float G = GeometrySmith(normal, V, L, roughness);
    float3 F = fresnelSchlick(max(dot(H, V), 0.0f), F0);
  
    float3 nominator = NDF * G * F;
    float denominator = 4 * max(dot(normal, V), 0.0f) * max(dot(normal, L), 0.0f) + 0.001;
    float3 specular = (nominator / denominator);
        
    float3 kS = F;
    float3 kD = float3(1.0f, 1.0f, 1.0f) - kS;
    kD *= 1.0f - metallic;
        
    float NdotL = max(dot(normal, L), 0.0f);
    return (kD * albedo / PI + specular) * radiance * NdotL;
}

float3 BlinnPhongPointLight(float3 albedo, float3 normal, float3 worldPos, uint index)
{
    float3 L = normalize(g_Lights[index].position - worldPos);
    float3 V = normalize(cameraPos - worldPos);
    float3 H = normalize(L + V);

    float NdotL = max(dot(normal, L), 0.0f);
    float NdotH = max(dot(normal, H), 0.0f);
    
    float specularPower = 32.0f;
    float specularStrength = 0.5f;

    float3 diffuse = albedo * NdotL;
    float3 specular = pow(NdotH, specularPower) * specularStrength;

    return (diffuse + specular) * g_Lights[index].color * g_Lights[index].strength;
}

float BlurShadowBilateral(uint lightIndex, float2 uv, int range, float3 centerWorldPos, float3 centerNormal)
{
    float2 shadowRes = g_Shadows[lightIndex].shadowResolution;
    float2 texelSize = 1.0f / shadowRes;

    float sum = 0.0f;
    float weightSum = 0.0f;

    for (int x = -range; x <= range; ++x)
    {
        for (int y = -range; y <= range; ++y)
        {
            float2 sampleUV = uv + float2(x, y) * texelSize;

            float shadowSample = raytracedShadowTexture.Sample(gSampler, float3(sampleUV, lightIndex)).r;

            float3 sampleWorldPos = worldPosDepthTexture.Sample(gSampler, sampleUV).xyz;
            float3 sampleNormal = normalize(normalTexture.Sample(gSampler, sampleUV).xyz);

            float normalWeight = saturate(dot(centerNormal, sampleNormal));

            float positionDistance = length(sampleWorldPos - centerWorldPos);
            
            float positionWeight = saturate(1.0f - positionDistance / 0.15f);

            // Reject different surfaces
            if (normalWeight < 0.75f)
                continue;

            if (positionDistance > 0.25f)
                continue;

            float spatialWeight = 1.0f / (1.0f + abs(x) + abs(y));

            float weight = normalWeight * positionWeight * spatialWeight;

            sum += shadowSample * weight;
            weightSum += weight;
        }
    }

    return sum / max(weightSum, 0.0001f);
}

float BlurAOBilateral(float2 uv, int range, float3 centerWorldPos, float3 centerNormal)
{
    float2 texelSize = 1.0f / screenSize.xy;

    float sum = 0.0f;
    float weightSum = 0.0f;

    for (int x = -range; x <= range; ++x)
    {
        for (int y = -range; y <= range; ++y)
        {
            float2 sampleUV = uv + float2(x, y) * texelSize;

            float aoSample = raytracedAOTexture.Sample(gSampler, sampleUV).r;

            float3 sampleWorldPos = worldPosDepthTexture.Sample(gSampler, sampleUV).xyz;
            float3 sampleNormal = normalize(normalTexture.Sample(gSampler, sampleUV).xyz);

            float normalWeight = saturate(dot(centerNormal, sampleNormal));
            float positionDistance = length(sampleWorldPos - centerWorldPos);

            if (normalWeight < 0.75f)
                continue;

            if (positionDistance > 0.25f)
                continue;

            float positionWeight = saturate(1.0f - positionDistance / 0.15f);
            float spatialWeight = 1.0f / (1.0f + abs(x) + abs(y));

            float weight = normalWeight * positionWeight * spatialWeight;

            sum += aoSample * weight;
            weightSum += weight;
        }
    }

    return sum / max(weightSum, 0.0001f);
}