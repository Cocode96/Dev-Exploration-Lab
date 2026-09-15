struct VertexOutput
{
    float4 position : SV_Position;
    float3 color : COLOR0;
};

VertexOutput VSMain(uint vertex_id : SV_VertexID)
{
    const float2 positions[3] = {
        float2(-0.78, -0.68), float2(0.0, 0.78), float2(0.78, -0.68)
    };
    const float3 colors[3] = {
        float3(0.95, 0.26, 0.34), float3(0.20, 0.85, 0.73), float3(0.32, 0.48, 1.0)
    };
    VertexOutput output;
    output.position = float4(positions[vertex_id], 0.5, 1.0);
    output.color = colors[vertex_id];
    return output;
}

float4 PSMain(VertexOutput input) : SV_Target
{
    return float4(input.color, 1.0);
}
