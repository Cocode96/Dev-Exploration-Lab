#include "Engine_Shader_Defines.hlsli"

matrix g_WorldMatrix, g_ViewMatrix, g_ProjMatrix;
float g_Time;

Texture2D g_Texture0 : register(t0);
Texture2D g_Texture1 : register(t1); // alpha 텍스처
Texture2D g_Texture2 : register(t2);
Texture2D g_Texture3 : register(t3);

bool g_UseAnimatedUV0;
bool g_UseAnimatedUV1;
bool g_UseAnimatedUV2;
bool g_UseAnimatedUV3;

float2 g_UVOffset0;
float2 g_UVOffset1;
float2 g_UVOffset2;
float2 g_UVOffset3;

float2 g_UVScale0;
float2 g_UVScale1;
float2 g_UVScale2;
float2 g_UVScale3;

float g_UVRotation0;
float g_UVRotation1;
float g_UVRotation2;
float g_UVRotation3;

float3 g_GradientColorBright; // 밝은 색상 적용색
float3 g_GradientColorDark; // 어두운 색상 적용색

float g_AlphaFade;

// 0 이면 블룸이펙트 칼라 rgb 안씀
// 1 이면 블룸 이펙트의 칼라 rgb만씀
// 중간이면 섞임
// strength 0~1 사이로 조정 가능
float4 g_BloomColor; // Bloom 효과 색상
float g_BloomStrength; // Bloom 효과 강도

float g_EmissiveStrength;

int g_SamplerIndex0 = 0; // g_Texture0의 샘플러 인덱스

float2 TransformUV(float2 uv, float2 offset, float2 scale, float rotation)
{
    // 중심을 기준으로 회전
    float2 centeredUV = uv - 0.5f;

    float s = sin(-rotation);
    float c = cos(-rotation);

    float2 rotated;
    rotated.x = centeredUV.x * c - centeredUV.y * s;
    rotated.y = centeredUV.x * s + centeredUV.y * c;

    return rotated * scale + 0.5f + offset;
}

float GetLuminance(float3 color)
{
    return dot(color.rgb, float3(0.2126, 0.7152, 0.0722)); // Rec.709 기준
}

struct WBParams
{
    int AlphaMode;
    int DepthMode;
    float pAlpha;
    float kAlpha;
    float kDepth;
};

cbuffer WB : register(b8)
{
    WBParams g_WB;
};

float CalcWeight(float alpha, float z_ndc)
{
    // α-측 (투명도에 의한 가중치)
    float clippedAlpha = max(1e-3f, saturate(alpha));

    float wA = (g_WB.AlphaMode == 0)
             ? pow(clippedAlpha, g_WB.pAlpha) * g_WB.kAlpha      // Pow 방식
             : 1.0f - exp(-clippedAlpha * g_WB.kAlpha); // LinExp 방식

    // 깊이-측 (거리 감쇠)
    float wD = (g_WB.DepthMode == 0)
             ? 1.0f
             : exp(-z_ndc * g_WB.kDepth); // 감쇠형: 가까울수록 1, 멀수록 감소

    return wA * wD;
}

struct VS_IN
{
    float3 vPosition : POSITION;
    float3 vNormal : NORMAL;
    float2 vTexcoord : TEXCOORD0;
    float3 vTangent : TANGENT;
};

struct VS_OUT
{
    float4 vPosition : SV_POSITION;
    float4 vNormal : NORMAL;
    float4 vTangent : TANGENT;
    float4 vBinormal : BINORMAL;
    float2 vTexcoord : TEXCOORD0;
    float4 vWorldPos : TEXCOORD1;
    float4 vProjPos : TEXCOORD2;

};

// 리턴값 VS_MAIN(float3 vPosition : POSITION, float2 vTexcoord : TEXCOORD0)
VS_OUT VS_MAIN(VS_IN In)
{
    /* 기타 변환들을 수행한다.*/
    VS_OUT Out = (VS_OUT) 0;

    matrix matWV, matWVP;

    matWV = mul(g_WorldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    Out.vPosition = mul(vector(In.vPosition, 1.f), matWVP);
    Out.vNormal = normalize(mul(vector(In.vNormal, 0.f), g_WorldMatrix));
    Out.vTangent = normalize(mul(vector(In.vTangent, 0.f), g_WorldMatrix));
    Out.vBinormal = vector(normalize(cross(Out.vNormal.xyz, Out.vTangent.xyz)), 0.f);
    Out.vTexcoord = In.vTexcoord;
    Out.vWorldPos = mul(vector(In.vPosition, 1.f), g_WorldMatrix);
    Out.vProjPos = Out.vPosition;

    return Out;
}

VS_OUT VS_Aurora(VS_IN In)
{
    VS_OUT Out = (VS_OUT) 0;

    float3 position = In.vPosition;

    // Z+으로 뻗은 평면을 기준으로 → x축 좌우로 흔들기
    float waveFreq = 4.0f;
    float waveAmp = 0.5f;
    float waveSpeed = 2.f;

    position.x += sin(position.z * waveFreq + g_Time.x * waveSpeed) * waveAmp;

    matrix matWV = mul(g_WorldMatrix, g_ViewMatrix);
    matrix matWVP = mul(matWV, g_ProjMatrix);

    Out.vPosition = mul(float4(position, 1.f), matWVP);
    Out.vNormal = normalize(mul(float4(In.vNormal, 0.f), g_WorldMatrix));
    Out.vTangent = normalize(mul(float4(In.vTangent, 0.f), g_WorldMatrix));
    Out.vBinormal = float4(normalize(cross(Out.vNormal.xyz, Out.vTangent.xyz)), 0.f);
    Out.vTexcoord = In.vTexcoord;
    Out.vWorldPos = mul(float4(position, 1.f), g_WorldMatrix);
    Out.vProjPos = Out.vPosition;

    return Out;
}

struct PS_IN
{
    float4 vPosition : SV_POSITION;
    float4 vNormal : NORMAL;
    float4 vTangent : TANGENT;
    float4 vBinormal : BINORMAL;
    float2 vTexcoord : TEXCOORD0;
    float4 vWorldPos : TEXCOORD1;
    float4 vProjPos : TEXCOORD2;
};

struct PS_OUT
{
    float4 AccColor : SV_TARGET0;
    float AccWeight : SV_TARGET1;
    float4 vEffectColor : SV_TARGET2; // 효과 색상
    float fStrength : SV_TARGET3; // 효과 색상
};

Texture2D maskingTexture, greenTexture, cyanTexture, blueTexture, g_DepthTexture;
float farZ = 500.0f, outerValue1 = 0.0f;

PS_OUT PS_MAIN(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 uv0 = g_UseAnimatedUV0 ? TransformUV(In.vTexcoord, g_UVOffset0, g_UVScale0, g_UVRotation0) : In.vTexcoord;
    float2 uv1 = g_UseAnimatedUV1 ? TransformUV(In.vTexcoord, g_UVOffset1, g_UVScale1, g_UVRotation1) : In.vTexcoord;
    vector tex0 = g_Texture0.Sample(g_LinearSampler, uv0);
    float alpha = tex0.a;
    if (g_UseAnimatedUV1)
    {
        vector maskColor = g_Texture1.Sample(g_LinearSampler, uv1);
        alpha = dot(maskColor.rgb, float3(0.2126, 0.7152, 0.0722));
    }

    alpha *= g_AlphaFade;
    float z_ndc = saturate(In.vProjPos.z / In.vProjPos.w);
    float weight = CalcWeight(alpha, z_ndc);

    Out.AccColor = float4(tex0.rgb * alpha * weight, alpha);
    float3 emissiveColor = tex0.rgb * g_EmissiveStrength;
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

PS_OUT PS_ColorBlend(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 uv0 = g_UseAnimatedUV0 ? TransformUV(In.vTexcoord, g_UVOffset0, g_UVScale0, g_UVRotation0) : In.vTexcoord;
    float2 uv1 = g_UseAnimatedUV1 ? TransformUV(In.vTexcoord, g_UVOffset1, g_UVScale1, g_UVRotation1) : In.vTexcoord;
    float4 tex = g_Texture0.Sample(g_LinearSampler, uv0);
    float luminance = dot(tex.rgb, float3(0.299, 0.587, 0.114));
    float3 blendedColor = lerp(g_GradientColorDark, g_GradientColorBright, saturate(luminance));

    float alpha = tex.a;
    if (g_UseAnimatedUV1)
    {
        float3 mask = g_Texture1.Sample(g_LinearSampler, uv1).rgb;
        alpha = dot(mask, float3(0.299, 0.587, 0.114));
    }

    alpha *= g_AlphaFade;
    float z_ndc = saturate(In.vProjPos.z / In.vProjPos.w);
    float weight = CalcWeight(alpha, z_ndc);

    Out.AccColor = float4(blendedColor * alpha * weight, alpha);
    float3 emissiveColor = tex.rgb * g_EmissiveStrength;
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

PS_OUT PS_FadeAlpha(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 uv0 = g_UseAnimatedUV0 ? TransformUV(In.vTexcoord, g_UVOffset0, g_UVScale0, g_UVRotation0) : In.vTexcoord;
    float2 uv1 = g_UseAnimatedUV1 ? TransformUV(In.vTexcoord, g_UVOffset1, g_UVScale1, g_UVRotation1) : In.vTexcoord;
    float4 texColor = g_Texture0.Sample(g_LinearSampler, uv0);

    float alpha = texColor.a;
    if (g_UseAnimatedUV1)
    {
        float3 maskColor = g_Texture1.Sample(g_LinearSampler, uv1).rgb;
        alpha = dot(maskColor, float3(0.2126, 0.7152, 0.0722));
    }

    alpha *= g_AlphaFade;
    float z_ndc = saturate(In.vProjPos.z / In.vProjPos.w);
    float weight = CalcWeight(alpha, z_ndc);

    Out.AccColor = float4(texColor.rgb * alpha * weight, alpha);
    float3 emissiveColor = texColor.rgb * g_EmissiveStrength;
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

PS_OUT PS_ColorBlendAlphaFade(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 uv0 = g_UseAnimatedUV0 ? TransformUV(In.vTexcoord, g_UVOffset0, g_UVScale0, g_UVRotation0) : In.vTexcoord;
    float2 uv1 = g_UseAnimatedUV1 ? TransformUV(In.vTexcoord, g_UVOffset1, g_UVScale1, g_UVRotation1) : In.vTexcoord;
    float4 texColor = g_Texture0.Sample(g_LinearSampler, uv0);

    float luminance = dot(texColor.rgb, float3(0.299, 0.587, 0.114));
    float3 blendedColor = lerp(g_GradientColorDark, g_GradientColorBright, saturate(luminance));

    float alpha = texColor.a;
    if (g_UseAnimatedUV1)
    {
        float3 maskColor = g_Texture1.Sample(g_LinearSampler, uv1).rgb;
        alpha = dot(maskColor, float3(0.2126, 0.7152, 0.0722));
    }

    alpha *= g_AlphaFade;
    float z_ndc = saturate(In.vProjPos.z / In.vProjPos.w);
    float weight = CalcWeight(alpha, z_ndc);

    Out.AccColor = float4(blendedColor * alpha * weight, alpha);
    float3 emissiveColor = texColor.rgb * g_EmissiveStrength;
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

PS_OUT PS_DEFAULT_CLAMP(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 uv0 = g_UseAnimatedUV0 ? TransformUV(In.vTexcoord, g_UVOffset0, g_UVScale0, g_UVRotation0) : In.vTexcoord;
    float2 uv1 = g_UseAnimatedUV1 ? TransformUV(In.vTexcoord, g_UVOffset1, g_UVScale1, g_UVRotation1) : In.vTexcoord;
    vector tex0 = g_Texture0.Sample(g_LinearClampSampler, uv0);
    float alpha = tex0.a;
    if (g_UseAnimatedUV1)
    {
        vector maskColor = g_Texture1.Sample(g_LinearClampSampler, uv1);
        alpha = dot(maskColor.rgb, float3(0.2126, 0.7152, 0.0722));
    }

    alpha *= g_AlphaFade;
    float z_ndc = saturate(In.vProjPos.z / In.vProjPos.w);
    float weight = CalcWeight(alpha, z_ndc);

    Out.AccColor = float4(tex0.rgb * alpha * weight, alpha);
    float3 emissiveColor = tex0.rgb * g_EmissiveStrength;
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

PS_OUT PS_COLOR_BLEND_CLAMP(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 uv0 = g_UseAnimatedUV0 ? TransformUV(In.vTexcoord, g_UVOffset0, g_UVScale0, g_UVRotation0) : In.vTexcoord;
    float2 uv1 = g_UseAnimatedUV1 ? TransformUV(In.vTexcoord, g_UVOffset1, g_UVScale1, g_UVRotation1) : In.vTexcoord;
    float4 tex = g_Texture0.Sample(g_LinearClampSampler, uv0);
    float luminance = dot(tex.rgb, float3(0.299, 0.587, 0.114));
    float3 blendedColor = lerp(g_GradientColorDark, g_GradientColorBright, saturate(luminance));

    float alpha = tex.a;
    if (g_UseAnimatedUV1)
    {
        float3 mask = g_Texture1.Sample(g_LinearClampSampler, uv1).rgb;
        alpha = dot(mask, float3(0.299, 0.587, 0.114));
    }

    alpha *= g_AlphaFade;
    float z_ndc = saturate(In.vProjPos.z / In.vProjPos.w);
    float weight = CalcWeight(alpha, z_ndc);

    Out.AccColor = float4(blendedColor * alpha * weight, alpha);
    float3 emissiveColor = tex.rgb * g_EmissiveStrength;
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

technique11 DefaultTechnique
{
    pass Default
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }

    pass ColorBlend
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_ColorBlend();
    }

    pass AlphaFade
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_FadeAlpha();
    }

    pass ColorBlendAlphaFade
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_ColorBlendAlphaFade();
    }

    pass Aurora
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_Aurora();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }

    pass DefaultClamp
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_DEFAULT_CLAMP();
    }

    pass ColorBlendClamp
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_COLOR_BLEND_CLAMP();
    }
}
