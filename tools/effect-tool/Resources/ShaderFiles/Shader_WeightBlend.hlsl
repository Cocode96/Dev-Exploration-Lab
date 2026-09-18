#include "Engine_Shader_Defines.hlsli"

struct VS_OUT
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
};

VS_OUT VS_FullscreenQuad(uint id : SV_VertexID)
{
    float2 positions[4] =
    {
        float2(-1, 1),
        float2(1, 1),
        float2(-1, -1),
        float2(1, -1)
    };

    float2 uvs[4] =
    {
        float2(0, 0),
        float2(1, 0),
        float2(0, 1),
        float2(1, 1)
    };

    VS_OUT Out;
    Out.vPosition = float4(positions[id], 0, 1);
    Out.vTexcoord = uvs[id];
    return Out;
}

matrix g_WorldMatrix;
matrix g_ViewMatrix;
matrix g_ProjMatrix;

Texture2D g_AccumColor;
Texture2D g_AccumWeight;

// ------------------------------------------------------
// Pixel Shader for WB-OIT Resolve
float4 PS_Resolve(VS_OUT In) : SV_Target
{
    float3 accum = g_AccumColor.Sample(g_LinearSampler, In.vTexcoord).rgb;
    float weight = g_AccumWeight.Sample(g_LinearSampler, In.vTexcoord).r;
    return float4(accum / max(weight, 1e-5f), 1.0f); // clamp to prevent NaN
}

// ------------------------------------------------------
// Technique for Transparency Resolve
technique11 DefaultTechnique
{
    pass TransparencyResolve
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_NoWrite, 0);
        SetBlendState(BS_Default, float4(0, 0, 0, 0), 0xffffffff);

        VertexShader = compile vs_5_0 VS_FullscreenQuad();
        PixelShader = compile ps_5_0 PS_Resolve();
    }
}
