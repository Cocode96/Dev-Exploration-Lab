#include "Engine_Shader_Defines.hlsli"

matrix g_WorldMatrix;
matrix g_ViewMatrix;
matrix g_ProjMatrix;

// 0 이면 블룸이펙트 칼라 rgb 안씀
// 1 이면 블룸 이펙트의 칼라 rgb만씀
// 중간이면 섞임
// strength 0~1 사이로 조정 가능
float4 g_BloomColor; // Bloom 효과 색상
float g_BloomStrength; // Bloom 효과 강도

float g_EmissiveStrength;

float g_FadeAlpha;

struct TRAIL_PARTICLE_ATTRIBUTE
{
    float3 vPosition;
    float fAge;

    float3 vForward;
    float fLifeRatio;

    float fWidth;
    float4 fColor;

    uint uTrailID;
    uint uIsHead;
};

StructuredBuffer<TRAIL_PARTICLE_ATTRIBUTE> g_InstanceBuffer : register(t0);

cbuffer TrailGS_CB : register(b1)
{
    uint g_frameCount;
    uint g_iInstanceCount;
};

struct VS_OUT
{
    float3 vPosition : POSITION;
    uint instanceID : SV_InstanceID;
};

struct GS_OUT
{
    float4 Position : SV_POSITION;
    float4 Color : COLOR0;
};

struct PS_OUT
{
    float4 AccColor : SV_Target0;
    float AccWeight : SV_Target1;
    float4 vEffectColor : SV_TARGET2; // 효과 색상
    float fStrength : SV_TARGET3; // 효과 색상
};

VS_OUT VS_MAIN(uint instanceID : SV_InstanceID)
{
    VS_OUT output;
    output.vPosition = float3(0, 0, 0);
    output.instanceID = instanceID;
    return output;
}

[maxvertexcount(4)]
void GS_MAIN(point VS_OUT input[1], inout TriangleStream<GS_OUT> Stream)
{
    uint idx = input[0].instanceID;
    if (idx >= g_iInstanceCount - 1)
        return;

    uint idx0 = (g_frameCount + g_iInstanceCount - idx) % g_iInstanceCount;
    uint idx1 = (g_frameCount + g_iInstanceCount - idx - 1) % g_iInstanceCount;

    TRAIL_PARTICLE_ATTRIBUTE seg0 = g_InstanceBuffer[idx0];
    TRAIL_PARTICLE_ATTRIBUTE seg1 = g_InstanceBuffer[idx1];

    float3 p0 = seg0.vPosition;
    float3 p1 = seg1.vPosition;

    float width0 = seg0.fWidth;
    float width1 = seg1.fWidth;

    float4 color0 = float4(seg0.fColor);
    float4 color1 = float4(seg1.fColor);

    // 각 방향 계산
    float3 camRight = normalize(float3(g_ViewMatrix._11, g_ViewMatrix._21, g_ViewMatrix._31));
    float3 offsetDir0 = camRight;
    float3 offsetDir1 = camRight;

    // Offset 방향 보간
    //float3 offsetDir0 = normalize(cross(forward0, camDir));
    //float3 offsetDir1 = normalize(cross(forward1, camDir));

    // fallback 보정
    if (length(offsetDir0) < 1e-4f)
        offsetDir0 = float3(0, 1, 0);
    if (length(offsetDir1) < 1e-4f)
        offsetDir1 = float3(0, 1, 0);

    float3 offset0 = offsetDir0 * width0 * 0.5f;
    float3 offset1 = offsetDir1 * width1 * 0.5f;

    float4 world0L = float4(p0 - offset0, 1);
    float4 world0R = float4(p0 + offset0, 1);
    float4 world1L = float4(p1 - offset1, 1);
    float4 world1R = float4(p1 + offset1, 1);

    matrix matVP = mul(g_ViewMatrix, g_ProjMatrix);
    GS_OUT v;

    v.Color = color0;
    v.Position = mul(world0L, matVP);
    Stream.Append(v);
    v.Position = mul(world0R, matVP);
    Stream.Append(v);

    v.Color = color1;
    v.Position = mul(world1L, matVP);
    Stream.Append(v);
    v.Position = mul(world1R, matVP);
    Stream.Append(v);

    Stream.RestartStrip();
}

[maxvertexcount(8)]
void GS_ORTHO_TRAIL(point VS_OUT input[1], inout TriangleStream<GS_OUT> Stream)
{
    uint idx = input[0].instanceID;
    if (idx >= g_iInstanceCount - 1)
        return;

    uint idx0 = (g_frameCount + g_iInstanceCount - idx) % g_iInstanceCount;
    uint idx1 = (g_frameCount + g_iInstanceCount - idx - 1) % g_iInstanceCount;

    TRAIL_PARTICLE_ATTRIBUTE seg0 = g_InstanceBuffer[idx0];
    TRAIL_PARTICLE_ATTRIBUTE seg1 = g_InstanceBuffer[idx1];

    float3 p0 = seg0.vPosition;
    float3 p1 = seg1.vPosition;

    float3 pMid = lerp(p0, p1, 0.5f); // 중간 위치

    float width0 = seg0.fWidth;
    float width1 = seg1.fWidth;
    float widthMid = lerp(width0, width1, 0.5f);

    float4 color0 = seg0.fColor;
    float4 color1 = seg1.fColor;
    float4 colorMid = lerp(color0, color1, 0.5f);

    float3 forward = p0 - p1;
    if (length(forward) < 1e-4f)
        return; // 너무 가까워서 offset 계산 불가

    forward = normalize(forward);
    float3 offsetDir = normalize(float3(-forward.y, forward.x, 0.f));
    if (length(offsetDir) < 1e-4f)
        offsetDir = float3(0.f, 1.f, 0.f);

    width0 = max(width0, 0.001f);
    width1 = max(width1, 0.001f);
    widthMid = max(widthMid, 0.001f);

    float3 offset0 = offsetDir * width0 * 0.5f;
    float3 offset1 = offsetDir * width1 * 0.5f;
    float3 offsetMid = offsetDir * widthMid * 0.5f;

    float4 world0L = float4(p0 - offset0, 1);
    float4 world0R = float4(p0 + offset0, 1);
    float4 worldMidL = float4(pMid - offsetMid, 1);
    float4 worldMidR = float4(pMid + offsetMid, 1);
    float4 world1L = float4(p1 - offset1, 1);
    float4 world1R = float4(p1 + offset1, 1);

    matrix matVP = mul(g_ViewMatrix, g_ProjMatrix);
    GS_OUT v;

    // 1st quad: p0 ~ pMid
    v.Color = color0;
    v.Position = mul(world0L, matVP); Stream.Append(v);
    v.Position = mul(world0R, matVP); Stream.Append(v);

    v.Color = colorMid;
    v.Position = mul(worldMidL, matVP); Stream.Append(v);
    v.Position = mul(worldMidR, matVP); Stream.Append(v);

    Stream.RestartStrip();

    // 2nd quad: pMid ~ p1
    v.Color = colorMid;
    v.Position = mul(worldMidL, matVP); Stream.Append(v);
    v.Position = mul(worldMidR, matVP); Stream.Append(v);

    v.Color = color1;
    v.Position = mul(world1L, matVP); Stream.Append(v);
    v.Position = mul(world1R, matVP); Stream.Append(v);

    Stream.RestartStrip();
}


float CalcWeight(float alpha, float z_ndc)
{
    float clippedAlpha = max(1e-3f, saturate(alpha));
    return pow(clippedAlpha, 1.0f);
}

PS_OUT PS_TrailWBOIT(GS_OUT input)
{
    PS_OUT Out;
    float alpha = input.Color.a * g_FadeAlpha;

    if (alpha <= 0.01f)
        discard;

    float z_ndc = 1.0f - saturate(input.Position.z / input.Position.w);
    float weight = CalcWeight(alpha, z_ndc);

    Out.AccColor = float4(input.Color.rgb * alpha * weight, alpha);
    float3 emissiveColor = input.Color.rgb * g_EmissiveStrength;
    Out.AccColor.rgb += emissiveColor * weight;

    Out.AccWeight = alpha * weight;

    Out.vEffectColor = g_BloomColor; // Bloom 효과 색상
    Out.fStrength = g_BloomStrength; // Bloom 효과 강도

    if (alpha < 0.01f)
    {
        Out.vEffectColor = float4(0.f, 0.f, 0.f, 0.f);
        Out.fStrength = 0.f;
    }

    return Out;
}


PS_OUT PS_TrailOrtho(GS_OUT input)
{
    PS_OUT Out;
    float alpha = input.Color.a * g_FadeAlpha;
    if (alpha <= 0.01f)
        discard;

    float z_ndc = 1.0f - saturate(input.Position.z / input.Position.w);
    float weight = CalcWeight(alpha, z_ndc);

    Out.AccColor = float4(input.Color.rgb * alpha * weight, alpha);
    float3 emissiveColor = input.Color.rgb * g_EmissiveStrength;
    Out.AccColor.rgb += emissiveColor * weight;

    Out.AccWeight = alpha * weight;

    Out.vEffectColor = g_BloomColor; // Bloom 효과 색상
    Out.fStrength = g_BloomStrength; // Bloom 효과 강도

    if (alpha < 0.01f)
    {
        Out.vEffectColor = float4(0.f, 0.f, 0.f, 0.f);
        Out.fStrength = 0.f;
    }

    return Out;
}

float4 PS_OrthoAlphaBlend(GS_OUT input) : SV_Target0
{
    float alpha = input.Color.a * g_FadeAlpha;
    if (alpha <= 0.01f)
        discard;

    float3 emissive = input.Color.rgb * g_EmissiveStrength;
    return float4(input.Color.rgb + emissive, alpha);
}

technique11 Trail_Technique
{
    pass TrailWBOIT
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = compile gs_5_0 GS_MAIN();
        PixelShader = compile ps_5_0 PS_TrailWBOIT();
    }

    pass OrthoTrail
    {
        SetRasterizerState(RS_Outline);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = compile gs_5_0 GS_ORTHO_TRAIL();
        PixelShader = compile ps_5_0 PS_TrailOrtho();
    }

    pass OrthoAlphaBlend
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_NoWrite, 0);
        SetBlendState(BS_AlphaBlend, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = compile gs_5_0 GS_ORTHO_TRAIL();
        PixelShader = compile ps_5_0 PS_OrthoAlphaBlend();
    }
}
