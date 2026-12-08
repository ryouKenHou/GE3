// Generates a single oversized triangle that covers the full screen using only
// SV_VertexID - no vertex/index buffer needed. Draw with DrawInstanced(3, 1, 0, 0).
struct FullscreenVSOutput
{
    float32_t4 position : SV_Position;
    float32_t2 texcoord : TEXCOORD0;
};

FullscreenVSOutput main(uint vertexId : SV_VertexID)
{
    FullscreenVSOutput output;

    // Maps vertexId 0,1,2 to a triangle covering [-1,-1] to [3,3] in clip space,
    // which fully covers the [-1,1] NDC screen after clipping.
    output.texcoord = float32_t2((vertexId << 1) & 2, vertexId & 2);
    output.position = float32_t4(output.texcoord.x * 2.0f - 1.0f, 1.0f - output.texcoord.y * 2.0f, 0.0f, 1.0f);

    return output;
}
