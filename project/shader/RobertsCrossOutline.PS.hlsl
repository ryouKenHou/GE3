// Roberts Cross edge detection on the scene normal + depth buffers, composited as an
// outline over the already-shaded scene color. Runs as a single fullscreen pass.

Texture2D<float32_t4> gSceneColor : register(t0);
Texture2D<float32_t4> gSceneNormal : register(t1);
Texture2D<float32_t> gSceneDepth : register(t2);
SamplerState gSampler : register(s0);

cbuffer OutlineParams : register(b0)
{
    float32_t2 texelSize;      // 1.0 / render target resolution
    float depthThreshold;      // edge sensitivity for depth discontinuities
    float normalThreshold;     // edge sensitivity for normal discontinuities
    float32_t4 outlineColor;   // rgb = outline tint, a = outline opacity multiplier
};

struct FullscreenVSOutput
{
    float32_t4 position : SV_Position;
    float32_t2 texcoord : TEXCOORD0;
};

float SampleDepth(float32_t2 uv)
{
    return gSceneDepth.Sample(gSampler, uv);
}

float32_t3 SampleNormal(float32_t2 uv)
{
    return gSceneNormal.Sample(gSampler, uv).rgb * 2.0f - 1.0f;
}

float32_t4 main(FullscreenVSOutput input) : SV_TARGET
{
    float32_t2 uv = input.texcoord;

    // Roberts Cross 2x2 diagonal taps.
    float32_t2 uv00 = uv;
    float32_t2 uv11 = uv + texelSize;
    float32_t2 uv10 = uv + float32_t2(texelSize.x, 0.0f);
    float32_t2 uv01 = uv + float32_t2(0.0f, texelSize.y);

    // --- Depth edge ---
    float d00 = SampleDepth(uv00);
    float d11 = SampleDepth(uv11);
    float d10 = SampleDepth(uv10);
    float d01 = SampleDepth(uv01);
    float depthGx = d00 - d11;
    float depthGy = d10 - d01;
    float depthEdge = sqrt(depthGx * depthGx + depthGy * depthGy);

    // --- Normal edge ---
    float32_t3 n00 = SampleNormal(uv00);
    float32_t3 n11 = SampleNormal(uv11);
    float32_t3 n10 = SampleNormal(uv10);
    float32_t3 n01 = SampleNormal(uv01);
    float normalGx = length(n00 - n11);
    float normalGy = length(n10 - n01);
    float normalEdge = sqrt(normalGx * normalGx + normalGy * normalGy);

    float edge = saturate(step(depthThreshold, depthEdge) + step(normalThreshold, normalEdge));

    float32_t4 sceneColor = gSceneColor.Sample(gSampler, uv);
    float32_t3 finalColor = lerp(sceneColor.rgb, outlineColor.rgb, edge * outlineColor.a);

    return float32_t4(finalColor, sceneColor.a);
    //return float32_t4(sceneColor.rgb, sceneColor.a);
}
