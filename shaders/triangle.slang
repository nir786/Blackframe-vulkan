

struct UniformCameraBuffer{
float4x4 realityDistorionField; 
};
ConstantBuffer<UniformCameraBuffer> ubo; 


struct VertexInput
{
    float3 Color;
    float3 Pos;
};
struct VertexOutput
{
    float4 sv_postion : SV_Position;
    float3 color;
};
static float4x4 rotation =
    float4x4(0.7071, 0.3536, 0.6124, 0.0, 0.0, 0.8660, -0.5000, 0.0, -0.7071, 0.3536, 0.6124, 0.0, 0.0, 0.0, 0.0, 1.0);

[shader("vertex")]
VertexOutput vertMain(VertexInput input )
{
    VertexOutput output;
    float4 position = mul(ubo.realityDistorionField, float4(input.Pos, 1.0));

    output.sv_postion = position;
    output.color = input.Color;
    return output;
}

[shader("fragment")]
float4 fragMain(VertexOutput vertIn) : SV_Target
{
    return float4(vertIn.color, 1.0);
}
