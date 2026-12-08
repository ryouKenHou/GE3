#include "Object3d.hlsli"

ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<DirectionalLight> gDirectionalLight : register(b1);

Texture2D<float32_t4> gTexture : register(t0);
SamplerState gSampler : register(s0);

struct PixelShaderOuput
{
    float32_t4 color : SV_TARGET0;
};

PixelShaderOutputMRT main(VertexShaderOutput input)
{    
    float4 transformedUV = mul(float32_t4(input.texcoord,0.0f, 1.0f), gMaterial.uvTransform);
    float32_t4 textureColor = gTexture.Sample(gSampler, transformedUV.xy);

    if (textureColor.a == 0.0f){
        discard;
    }

    PixelShaderOutputMRT output;

    //output.color = float4(input.texcoord.x, input.texcoord.y, 0.0f, 1.0f);
    //return output;

    if (gMaterial.enableLighting != 0) {
        float NdotL = dot(normalize(input.normal), -gDirectionalLight.direction);
        float cos = saturate(pow(NdotL*0.5f+0.5f, 2.0f ));
        output.color.rgb = gMaterial.color.rgb * textureColor.rgb * gDirectionalLight.color.rgb * cos * gDirectionalLight.intensity;
        output.color.a = gMaterial.color.a * textureColor.a;
    }
    else {
        output.color = gMaterial.color * textureColor;
    }

    if (output.color.a == 0.0f)
    {
        discard;
    }

    output.color.rgb += gMaterial.effectColor.rgb * gMaterial.effectColorIntensity;

    // Encode normal from [-1,1] to [0,1] so it survives storage in an UNORM render target.
    output.normal = float32_t4(normalize(input.normal) * 0.5f + 0.5f, 1.0f);

    return output;
}