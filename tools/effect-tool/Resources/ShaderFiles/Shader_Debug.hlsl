#include "Engine_Shader_Defines.hlsli"

cbuffer MatrixBuffer : register(b0)
{
    matrix g_WorldMatrix;
    matrix g_ViewMatrix;
    matrix g_ProjMatrix;
};
struct VS_IN
{
    float3 Pos : POSITION;
};

struct PS_IN
{
    float4 Pos : SV_POSITION;
};

PS_IN VS_MAIN(VS_IN input)
{
    PS_IN output;
    output.Pos = mul(float4(input.Pos, 1.0f), g_WorldMatrix);
    output.Pos = mul(output.Pos, g_ViewMatrix);
    output.Pos = mul(output.Pos, g_ProjMatrix);
    return output;
}

// Pixel Shader
cbuffer ColorBuffer : register(b1)
{
    float4 g_vColor;
};

float4 PS_MAIN(PS_IN input) : SV_Target
{
    return g_vColor;
}

technique11 DefaultTechnique
{
    pass Default
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }

}
