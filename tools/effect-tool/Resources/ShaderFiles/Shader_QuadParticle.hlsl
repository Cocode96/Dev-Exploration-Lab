#include "Engine_Shader_Defines.hlsli"

Texture2D g_DiffuseTexture;

uint g_iInstanceCount;
float g_fDeltaTime;
matrix g_WorldMatrix, g_ViewMatrix, g_ProjMatrix;
float2 g_vSpriteUVOffset;
float2 g_vSpriteUVScale;

// 0 이면 블룸이펙트 칼라 rgb 안씀
// 1 이면 블룸 이펙트의 칼라 rgb만씀
// 중간이면 섞임
// strength 0~1 사이로 조정 가능
float4 g_BloomColor; // Bloom 효과 색상
float g_BloomStrength; // Bloom 효과 강도

float g_EmissiveStrength;

// === Vertex Structure (Quad 정점당)
struct VS_IN
{
    float3 vPosition : POSITION;
    float2 vTexcoord : TEXCOORD0;
};

// === Instance Structure (Compute Shader에서 채움)
struct QUAD_PARTICLE_ATRRIBUTE
{
    float4x4 matWorld; // 위치, 회전, 스케일이 포함된 월드 행렬

    float4 startColor; // 시작 색상
    float4 endColor; // 종료 색상

    float lifetime;
    float maxLifetime;

    float3 vRotation; // XYZ 회전값 (라디안) ← 기존 단일 rotation 제거
    float3 vAngularVelocity; // 회전 속도 (축마다 따로 두려면 _float3으로)

    float3 vVelocity; // 방향 포함 속도 벡터
    float3 vAcceleration; // 추가: 가속도 (중력 포함)

    float speed; // 속도 (velocity 대신 사용할 경우)
    float2 size;
};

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

float3 HSVtoRGB(float h, float s, float v)
{
    float4 K = float4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
    float3 p = abs(frac(h + float3(0.0, 1.0 / 3.0, 2.0 / 3.0)) * 6.0 - K.www);
    return v * lerp(K.xxx, saturate(p - K.xxx), s);
}

// === Shader Output
struct VS_OUT
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
    float4 vColor : COLOR0;
    float2 vLifeTime : TEXCOORD1;
};

// === StructuredBuffer from Compute Shader
StructuredBuffer<QUAD_PARTICLE_ATRRIBUTE> g_InstanceBuffer : register(t0);

VS_OUT VS_MAIN(VS_IN In, uint InstanceID : SV_InstanceID)
{
    VS_OUT Out = (VS_OUT) 0;

    QUAD_PARTICLE_ATRRIBUTE inst = g_InstanceBuffer[InstanceID];

    float lifeRatio = saturate(inst.lifetime / max(inst.maxLifetime, 0.0001f));
    float4 color = lerp(inst.startColor, inst.endColor, lifeRatio);

    float4 worldPos = mul(float4(In.vPosition, 1.0f), mul(inst.matWorld, g_WorldMatrix));
    float4 viewPos = mul(worldPos, g_ViewMatrix);
    float4 projPos = mul(viewPos, g_ProjMatrix);

    Out.vPosition = projPos;
    Out.vTexcoord = In.vTexcoord * g_vSpriteUVScale + g_vSpriteUVOffset;
    Out.vColor = color;
    Out.vLifeTime = float2(inst.lifetime, inst.maxLifetime);

    return Out;
}

VS_OUT VS_VELOCITY_ROTATION(VS_IN In, uint InstanceID : SV_InstanceID)
{
    VS_OUT Out = (VS_OUT) 0;

    QUAD_PARTICLE_ATRRIBUTE inst = g_InstanceBuffer[InstanceID];

    float lifeRatio = saturate(inst.lifetime / max(inst.maxLifetime, 0.0001f));
    float4 color = lerp(inst.startColor, inst.endColor, lifeRatio);

    // Velocity 기반 회전 각도 계산 (Z축 기준)
    float angle = atan2(inst.vVelocity.y, inst.vVelocity.x); // XY 평면 기준 회전
    float cosA = cos(angle);
    float sinA = sin(angle);

    // 쿼드 정점 회전 (스크린 평면상 Z축 회전)
    float2 rotated = float2(
        In.vPosition.x * cosA - In.vPosition.y * sinA,
        In.vPosition.x * sinA + In.vPosition.y * cosA
    );

    float3 localPos = float3(rotated.xy, In.vPosition.z); // Z는 그대로
    float4 rotatedLocal = float4(localPos, 1.0f);

    float4 worldPos = mul(rotatedLocal, mul(inst.matWorld, g_WorldMatrix));
    float4 viewPos = mul(worldPos, g_ViewMatrix);
    float4 projPos = mul(viewPos, g_ProjMatrix);

    Out.vPosition = projPos;
    Out.vTexcoord = In.vTexcoord * g_vSpriteUVScale + g_vSpriteUVOffset;
    Out.vColor = color;
    Out.vLifeTime = float2(inst.lifetime, inst.maxLifetime);

    return Out;
}

struct PS_IN
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
    float4 vColor : COLOR0;
    float2 vLifeTime : TEXCOORD1;
};

struct PS_OUT
{
    float4 AccColor : SV_TARGET0;
    float AccWeight : SV_TARGET1; // R16_FLOAT  (R채널 하나)
    float4 vEffectColor : SV_TARGET2; // 효과 색상
    float fStrength : SV_TARGET3; // 효과 색상
};

//struct PS_OUT
//{
//    float4 Color : SV_TARGET0;
//};

PS_OUT PS_MAIN(PS_IN In)
{
    PS_OUT Out;

    if (In.vLifeTime.x >= In.vLifeTime.y)
        discard;

    float4 texColor = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);
    texColor *= In.vColor;

    if (texColor.a < 0.1f)
        discard;

    float z_ndc = 1.0f - saturate(In.vPosition.z / In.vPosition.w);
    float weight = CalcWeight(texColor.a, z_ndc);

    Out.AccColor = float4(texColor.rgb * weight, texColor.a); // A는 누적에 영향 X
    float3 emissiveColor = texColor.rgb * g_EmissiveStrength;
    Out.AccColor.rgb += emissiveColor * weight;

    Out.AccWeight = weight;
    Out.vEffectColor = g_BloomColor; // Bloom 효과 색상
    Out.fStrength = g_BloomStrength; // Bloom 효과 강도

    float alpha = texColor.a;
    if (alpha < 0.01f)
    {
        Out.vEffectColor = float4(0.f, 0.f, 0.f, 0.f);
        Out.fStrength = 0.f;
    }

    return Out;
}

PS_OUT PS_GRAYSCALE_DISCARD(PS_IN In)
{
    PS_OUT Out;

    if (In.vLifeTime.x >= In.vLifeTime.y)
        discard;

    float4 texColor = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);
    float luminance = dot(texColor.rgb, float3(0.299, 0.587, 0.114));

    if (luminance < 0.1f)
        discard;

    texColor.rgb = luminance.xxx;
    texColor.rgb *= In.vColor.rgb;
    texColor.a *= In.vColor.a;

    if (texColor.a <= 0.01f)
        discard;

    float z_ndc = 1.0f - saturate(In.vPosition.z / In.vPosition.w);
    float weight = CalcWeight(texColor.a, z_ndc);

    Out.AccColor = float4(texColor.rgb * weight, texColor.a);
    float3 emissiveColor = texColor.rgb * g_EmissiveStrength;
    Out.AccColor.rgb += emissiveColor * weight;

    Out.AccWeight = weight;
    Out.vEffectColor = g_BloomColor; // Bloom 효과 색상
    Out.fStrength = g_BloomStrength; // Bloom 효과 강도

    float alpha = texColor.a;
    if (alpha < 0.0001f)
    {
        Out.vEffectColor = float4(0.f, 0.f, 0.f, 0.f);
        Out.fStrength = 0.f;
    }

    return Out;
}


PS_OUT PS_RGBWithGrayscaleDiscard(PS_IN In)
{
    PS_OUT Out;

    if (In.vLifeTime.x >= In.vLifeTime.y)
        discard;

    float4 texColor = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);

    // 밝기 기반 알파 마스킹
    float luminance = dot(texColor.rgb, float3(0.299, 0.587, 0.114));
    float threshold = 0.10;
    float visibility = saturate((luminance - threshold) / (1.0 - threshold));
    texColor.a *= visibility;

    if (texColor.a <= 0.01f)
        discard;

    // 수명 기반 Hue → HSV to RGB
    float hue = frac(In.vLifeTime.x / In.vLifeTime.y);
    float3 rainbow = HSVtoRGB(hue, 1.0, 1.0);
    texColor.rgb = rainbow * In.vColor.rgb;
    texColor.a *= In.vColor.a;

    float z_ndc = 1.0f - saturate(In.vPosition.z / In.vPosition.w);
    float weight = CalcWeight(texColor.a, z_ndc);

    Out.AccColor = float4(texColor.rgb * weight, texColor.a);
    float3 emissiveColor = texColor.rgb * g_EmissiveStrength;
    Out.AccColor.rgb += emissiveColor * weight;

    Out.AccWeight = weight;
    Out.vEffectColor = g_BloomColor;
    Out.fStrength = g_BloomStrength;

    float alpha = texColor.a;
    if (alpha < 0.01f)
    {
        Out.vEffectColor = float4(0.f, 0.f, 0.f, 0.f);
        Out.fStrength = 0.f;
    }

    return Out;
}

technique11 DefaultTechnique
{
    pass DefaultPass
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0, 0, 0, 0), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }

    pass GrayscaleDiscardPass
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_GRAYSCALE_DISCARD(); // 전용 패스
    }

    pass RGBWithGrayscaleDiscardPass
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_RGBWithGrayscaleDiscard();
    }

    pass DefaultPassRotation
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0, 0, 0, 0), 0xffffffff);
        VertexShader = compile vs_5_0 VS_VELOCITY_ROTATION();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }

    pass GrayscaleDiscardRotationPass
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_VELOCITY_ROTATION();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_GRAYSCALE_DISCARD();
    }

    pass RGBWithGrayscaleDiscardRotationPass
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_VELOCITY_ROTATION();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_RGBWithGrayscaleDiscard();
    }
}
