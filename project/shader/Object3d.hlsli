struct VertexShaderOutput
{
    float32_t4 position : SV_Position;
    float32_t2 texcoord : TEXCOORD0;
    float32_t3 normal : NORMAL0;
};

struct VertexShaderInput
{
    float32_t4 position : POSITION0;
    float32_t2 texcoord : TEXCOORD0;
    float32_t3 normal : NORMAL0;
};

struct ParticleVertexShaderOutput
{
    float32_t4 position : SV_Position;
    float32_t2 texcoord : TEXCOORD0;
    float32_t3 normal : NORMAL0;
    float32_t4 color : COLOR0;
};

struct ParticleVertexShaderInput
{
    float32_t4 position : POSITION0;
    float32_t2 texcoord : TEXCOORD0;
    float32_t3 normal : NORMAL0;
    uint instanceId : SV_InstanceID;
};

struct DirectionalLight
{
    float32_t4 color;
    float32_t3 direction;
    float intensity;
};

struct Material
{
    float32_t4 color;
    int32_t enableLighting;
    float effectColorIntensity;
    float2 padding;
    float32_t4 effectColor;
    float32_t4x4 uvTransform;
};

// Shared MRT output for opaque/toon scene passes: SV_TARGET0 is the lit color,
// SV_TARGET1 is the world-space normal encoded into [0,1] for the outline post-process pass.
struct PixelShaderOutputMRT
{
    float32_t4 color : SV_TARGET0;
    float32_t4 normal : SV_TARGET1;
};

struct TransformationMatrix
{
    float32_t4x4 WVP;
    float32_t4x4 World;
};