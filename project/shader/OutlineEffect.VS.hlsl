struct TransformationMatrix
{
    float32_t4x4 WVP;
    float32_t4x4 World;
};

struct VertexShaderInput
{
    float32_t4 position : POSITION0;
    float32_t2 texcoord : TEXCOORD0;
    float32_t3 normal : NORMAL0;
};

struct VertexShaderOutput
{
    float32_t4 position : SV_Position;
};

ConstantBuffer<TransformationMatrix> gTransformationMatrix : register(b0);

// How far to push the shell out, in object space units. Expose via a CBV
// or just hardcode/tweak for now.
static const float kOutlineWidth = 0.05f;

VertexShaderOutput main(VertexShaderInput input)
{
    VertexShaderOutput output;
    float3 expanded = input.position.xyz + normalize(input.normal) * kOutlineWidth;
    output.position = mul(float32_t4(expanded, 1.0f), gTransformationMatrix.WVP);
    return output;
}