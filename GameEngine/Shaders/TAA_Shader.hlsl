Texture2D<float4> gColorTexture : register(t5); // current lit frame
Texture2D velocityVectorTexture : register(t4, space0);
Texture2D<float4> gHistoryTexture : register(t0, space12); // last TAA output
SamplerState gSampler : register(s0);

cbuffer PostProcessConstants : register(b5)
{
    float2 invScreenSize;
    float contrastThreshold;
    float blendStrength;
    float blendFactor; // start with 0.1
    float historyValid; // 0 on first frame, resize, camera cut
    float2 padding;
};

struct PSInput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
};

struct TAAOutput
{
    float4 color : SV_Target0; // backbuffer
    float4 history : SV_Target1; // read next frame
};

TAAOutput Main(PSInput input)
{
    int2 pixel = int2(input.position.xy);
    float3 current = gColorTexture.Load(int3(pixel, 0)).rgb;

    float2 velocity = velocityVectorTexture.Load(int3(pixel, 0)).xy;
    float2 prevUV = input.uv - velocity;

    float3 result = current;

    if (historyValid >= 0.5f && all(prevUV >= 0.0f) && all(prevUV <= 1.0f))
    {
        // Range of colors around this pixel
        float3 minColor = current;
        float3 maxColor = current;
        for (int y = -1; y <= 1; ++y)
        {
            for (int x = -1; x <= 1; ++x)
            {
                float3 c = gColorTexture.Load(int3(pixel + int2(x, y), 0)).rgb;
                minColor = min(minColor, c);
                maxColor = max(maxColor, c);
            }
        }

        float3 history = gHistoryTexture.SampleLevel(gSampler, prevUV, 0).rgb;
        history = clamp(history, minColor, maxColor); // limits ghosting

        result = lerp(history, current, blendFactor);
    }

    TAAOutput output;
    output.color = float4(result, 1.0f);
    output.history = float4(result, 1.0f);
    return output;
}