struct VertexShaderOutput
{
    float32_t4 position : SV_Position;
};

struct PixelShaderOutput
{
    float32_t4 color : SV_TARGET0;
};

PixelShaderOutput main(VertexShaderOutput input)
{
    PixelShaderOutput output;
    output.color = float32_t4(0.05f, 0.05f, 0.1f, 1.0f); // solid outline color
    return output;
}