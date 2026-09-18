#include "Engine_Shader_Defines.hlsli"
#include "Shader_Deferred_Common.hlsli"

#define NUM_CASCADES 4

// 캐스케이드 섀도우 행렬 (Render_Deferred 에서 업데이트)
cbuffer CB_Shadow : register(b2)
{
    matrix g_LightViewMatrix[NUM_CASCADES];
    matrix g_LightProjMatrix[NUM_CASCADES];
    vector g_cascadeSplit;
    int    g_cascadeIndex;
    float3 _pad_shadow;
}

// 스크린 이펙트 파라미터 (Dimmed / Vignette 등 화면에 뭔가를 씌우는 패스에서 업데이트)
cbuffer CB_PostProcess : register(b5)
{
    // g_VignetteParam.x : 보간을 시작하는 x (화면 중앙을 기준으로, 몇 좌표가 지나야 블러가 시작되는가)
    // g_VignetteParam.y : 보간하는 길이 y (.x로부터, 해당 좌표 개수까지만 0~1로 보간하고, 이 이후는 1이 된다)
    // g_VignetteParam.z : B의 최대값 (0~1)
    // g_VignetteParam.w : 0
    vector g_VignetteParam;
    float2 g_Viewport;
    float  g_fDimmedColor;
    float  _pad_pp;
}

Texture2D   g_RenderTargetTexture;
Texture2D   g_NormalTexture;
Texture2D   g_ShadeTexture;

/* 모든 픽셀들은 픽셀 당 표현해야할 다른 재질정보를 가지기 때문. */
Texture2D g_DiffuseTexture;

Texture2D g_DepthTexture;
Texture2D g_SpecularTexture;
Texture2D g_RimTexture;
Texture2D g_LightDepthTexture0;
Texture2D g_LightDepthTexture1;
Texture2D g_LightDepthTexture2;
Texture2D g_LightDepthTexture3;
Texture2D g_BackBufferTexture;
Texture2D g_BlurTexture;
Texture2D<float4> g_AccumColor;
Texture2D<float>  g_AccumWeight;
Texture2D<float4> g_EffectColor;
Texture2D<float>  g_EffectStrength;

VS_OUT VS_MAIN(VS_IN In)
{
    VS_OUT Out = (VS_OUT)0;

    matrix matWV, matWVP;

    matWV  = mul(g_WorldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    Out.vPosition = mul(vector(In.vPosition, 1.f), matWVP);
    Out.vTexcoord = In.vTexcoord;

    return Out;
}

struct PS_WBOIT_IN
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
};

struct PS_OUT
{
    /* 백버퍼*/
    vector vColor : SV_TARGET0;
};

struct PS_DEFERRED_OUT
{
    /* 백버퍼*/
    vector vColor    : SV_TARGET0;
    vector vSubColor : SV_TARGET1;
    vector vMask     : SV_TARGET2; // 추후 float 으로 변경 예정
};

PS_OUT PS_MAIN(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float4 color = g_RenderTargetTexture.Sample(g_LinearSampler, In.vTexcoord);

    if (color.a < 0.01f)
        discard;

    Out.vColor = color;
    return Out;
}

PS_DEFERRED_OUT PS_MAIN_DEFERRED(PS_IN In)
{
    PS_DEFERRED_OUT Out = (PS_DEFERRED_OUT) 0;

    vector vDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);
    if (vDiffuse.a < 0.1f)
        discard;

    // 깊이 복원
    vector vDepthDesc = g_DepthTexture.Sample(g_LinearSampler, In.vTexcoord);
    float ndcZ   = vDepthDesc.x; // 원근있는 카메라의 position z / w
    float fViewZ = vDepthDesc.y * 500.f; // 원근있는 카메라의 w를 500으로 나눈 값에 다시 500을 곱해줌

    vector vNdcPos;
    vNdcPos.x = In.vTexcoord.x * 2.f - 1.f;
    vNdcPos.y = In.vTexcoord.y * -2.f + 1.f;
    vNdcPos.z = ndcZ;
    vNdcPos.w = 1.f;

    // NDC 에서 ClipSpace로 가기 위해, Projection의 W 값을 곱하기
    vector vClipPos = vNdcPos * fViewZ;

    // ClipSpace에서 ViewSpace로 가기 위하여, ProjInv를 곱한 후, 동차좌표로 전환(w=1)
    vector vViewPos = mul(vClipPos, g_ProjMatrixInv);
    vViewPos /= vViewPos.w; // 동차좌표로 변환
    float viewPosZ = vViewPos.z;

    vector vWorldPos = mul(vViewPos, g_ViewMatrixInv);

    // 조명/스펙/림 샘플
    float emissive = saturate(vDepthDesc.z); // 뜬금없지만, 뎁스랑 같이 사는 중
    vector vShade = g_ShadeTexture.Sample(g_LinearSampler, In.vTexcoord);
    vShade = lerp(vShade, float4(1, 1, 1, 1), emissive);
    vector vSpecular = g_SpecularTexture.Sample(g_LinearSampler, In.vTexcoord);
    vector vRimLight = g_RimTexture.Sample(g_LinearSampler, In.vTexcoord);

    // 최종 색
    vector color = vDiffuse * vShade + vSpecular;
    float rimAlhpa = vDepthDesc.a; // 뜬금없지만, 뎁스랑 같이 사는 중
    vRimLight *= rimAlhpa;
    color.rgb = lerp(color.rgb, vRimLight.rgb, abs(vRimLight.a));
    color.a = 1.0f;

    // Cascade Shadow 연산
    float4 shadow = float4(0, 0, 0, 0);
    for (int i = 0; i < NUM_CASCADES; ++i)
    {
        matrix cascadeView = g_LightViewMatrix[i];
        matrix cascadeProj = g_LightProjMatrix[i];
        vector vLightSpacePos = mul(vWorldPos, cascadeView);
        vLightSpacePos = mul(vLightSpacePos, cascadeProj);
        vLightSpacePos /= vLightSpacePos.w;
        float fCurrentNdcZ = saturate(vLightSpacePos.z); // far을 벗어나는 경우가 있음

        float2 vShadowTexcoord;
        vShadowTexcoord.x = vLightSpacePos.x * 0.5f + 0.5f;
        vShadowTexcoord.y = vLightSpacePos.y * -0.5f + 0.5f;

        float fStoredNdcZ = 0;
        if (i == 0)
            fStoredNdcZ = g_LightDepthTexture0.Sample(g_BorderOneSampler, vShadowTexcoord).x;
        else if (i == 1)
            fStoredNdcZ = g_LightDepthTexture1.Sample(g_BorderOneSampler, vShadowTexcoord).x;
        else if (i == 2)
            fStoredNdcZ = g_LightDepthTexture2.Sample(g_BorderOneSampler, vShadowTexcoord).x;
        else if (i == 3)
            fStoredNdcZ = g_LightDepthTexture3.Sample(g_BorderOneSampler, vShadowTexcoord).x;

        float fShadowBias = 0.01f;
        bool isInShadow = fCurrentNdcZ - fShadowBias > fStoredNdcZ;
        if (isInShadow)
            shadow = float4(1, 1, 1, 1);

        // Cascade 된 라이트맵의 Texcoord를 확인하는 디버그
        //if (i == 1)
        //{
        //    if (0.99f < vShadowTexcoord.x && vShadowTexcoord.x < 1.01f)
        //        color = float4(1, 0, 0, 1);
        //    if (0.99f < vShadowTexcoord.y && vShadowTexcoord.y < 1.01f)
        //        color = float4(1, 0, 0, 1);
        //    if (-0.01f < vShadowTexcoord.x && vShadowTexcoord.x < 0.01f)
        //        color = float4(0, 1, 0, 1);
        //    if (-0.01f < vShadowTexcoord.y && vShadowTexcoord.y < 0.01f)
        //        color = float4(0, 1, 0, 1);

        //    if (vShadowTexcoord.y < -0.01f)
        //        color *= float4(0.5f, 1, 0.5f, 1);
        //    if (vShadowTexcoord.x < -0.01f)
        //        color *= float4(0.5f, 1, 0.5f, 1);

        //    if (1.01f < vShadowTexcoord.x)
        //        color *= float4(1.0f, 0.5f, 0.5f, 1);
        //    if (1.01f < vShadowTexcoord.y)
        //        color *= float4(1.0f, 0.5f, 0.5f, 1);
        //}
    }

    Out.vColor    = color;
    Out.vSubColor = shadow * (1 - emissive); // emissive 가 존재한다면, 그림자 연산 제외
    Out.vMask     = float4(emissive.x, 0, 0, 0);

    return Out;
}

float g_fWeights[13] =
{
    0.0561, 0.1353, 0.278, 0.4868, 0.7261, 0.9231, 1.f, 0.9231, 0.7261, 0.4868, 0.278, 0.1353, 0.0561
    //1,1,1,1,1,1,1,1,1,1,1,1,1
   // 0.f,0.f,0.f,0.f,0.f,0.f,1.f,0.f,0.f,0.f,0.f,0
};

PS_OUT PS_MAIN_BLUR_X(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 vTexcoord;
    float4 vColor;

    for (int i = -6; i < 7; ++i)
    {
        vTexcoord = float2(In.vTexcoord.x + (i / 1920.f), In.vTexcoord.y);
        vColor += g_fWeights[i + 6] * g_BackBufferTexture.Sample(g_LinearClampSampler, vTexcoord);
    }

    Out.vColor = vColor / 6.0f;
    return Out;
}

PS_OUT PS_MAIN_BLUR_Y(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 vTexcoord;
    float4 vColor;

    for (int i = -6; i < 7; ++i)
    {
        vTexcoord = float2(In.vTexcoord.x, In.vTexcoord.y + (i / 1920.f));
        vColor += g_fWeights[i + 6] * g_BlurTexture.Sample(g_LinearClampSampler, vTexcoord);
    }

    Out.vColor = vColor / 6.0f;
    return Out;
}

PS_OUT PS_BACKCOPY(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;
    Out.vColor = g_BackBufferTexture.Sample(g_LinearClampSampler, float2(In.vTexcoord.x, In.vTexcoord.y));
    return Out;
}

PS_DEFERRED_OUT PS_WEIGHTED_BLEND(PS_WBOIT_IN In)
{
    PS_DEFERRED_OUT Out;

    float4 backBuffer  = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    float4 accumColor  = g_AccumColor.Sample(g_LinearClampSampler, In.vTexcoord);
    float  wSum        = g_AccumWeight.Sample(g_LinearClampSampler, In.vTexcoord).r;

    if (accumColor.a < 0.001f || wSum < 1e-4f)
    {
        Out.vColor    = float4(backBuffer.rgb, 1);
        Out.vSubColor = float4(0, 0, 0, 0);
        Out.vMask     = float4(0, 0, 0, 0);
        return Out;
    }

    float3 accC   = accumColor.rgb;
    float3 outRGB = accC / clamp(wSum, 1e-4f, 5e4f);
    float4 resWB  = float4(outRGB, saturate(wSum));
    Out.vColor = float4(lerp(backBuffer.rgb, resWB.rgb, resWB.a), 1);

    // 렌더 타겟에서 이펙트 정보를 읽는다
    float4 effectColor = g_EffectColor.Sample(g_LinearClampSampler, In.vTexcoord);
    float  strength    = g_EffectStrength.Sample(g_LinearClampSampler, In.vTexcoord).r;

    float  alpha = saturate(wSum) * min(strength, 1);
    float3 color = lerp(outRGB, effectColor.rgb, effectColor.a) * step(0.01f, alpha);

    Out.vSubColor = float4(color, alpha);

    float maskValue = max(0, alpha * (strength - 1.0f));
    Out.vMask = float4(maskValue.xxxx);

    return Out;
}

PS_OUT PS_SHADOW(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float4 color  = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    float4 shadow = g_RenderTargetTexture.Sample(g_LinearClampSampler, In.vTexcoord); // 일반 그림자, SSAO 등이 합쳐진 값일 수 있음

    shadow = saturate(shadow); // 0 ~ 1. 그림자가 강한 구역이 1
    color *= (1 - shadow * 0.3f);
    Out.vColor = color;
    return Out;
}

PS_OUT PS_DEPTH_SHADOW_LERP(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float4 baseColor  = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    float4 target     = g_RenderTargetTexture.Sample(g_LinearClampSampler, In.vTexcoord); // 그림자를 블러한 값
    float4 vDepthDesc = g_DepthTexture.Sample(g_LinearSampler, In.vTexcoord);
    float  lerpValue  = vDepthDesc.y * 500.0f; // 거리

    float farer  = 4;
    float closer = 1.0f;

    float t1    = saturate((lerpValue - closer) / (farer - closer)); // 4~30 범위 → 0~1
    float eased = smoothstep(0.0, 1.0, t1); // 부드러운 상승
    float base  = lerp(0.3, 0.7, eased); // 0.3 → 0.9

    float t2   = saturate((lerpValue - farer) / (500.0 - farer)); // 30~500 → 0~1
    float tail = t2 * 0.2; // 0.0 ~ 0.2

    float lerpPoint = base + tail;
    lerpPoint = max(0.2, lerpPoint); // 최소 0.2부터 시작

    Out.vColor = lerp(baseColor, target, lerpPoint);
    return Out;
}

PS_OUT PS_SKILL_MASK_LERP(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;
    // LEGACY !!!!! 현재 안씀 !!!!
    return Out;
}

PS_OUT PS_DIMMED(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float4 diffuse    = g_DiffuseTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    float4 blinkColor = COLOR_PALETTE[int(g_fDimmedColor)];
    float  blinkAlpha = g_fDimmedColor - int(g_fDimmedColor);

    Out.vColor.xyz = lerp(diffuse.xyz, blinkColor.xyz, blinkAlpha);
    Out.vColor.w   = diffuse.a;
    return Out;
}

PS_OUT PS_VIGNETTE(PS_IN In)
{
    // 화면의 중앙일수록 A, 화면의 외곽일수록 B를 보여주는 효과
    PS_OUT Out = (PS_OUT) 0;

    float4 A = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    float4 B = g_BlurTexture.Sample(g_LinearClampSampler, In.vTexcoord);

    float focusRange = g_VignetteParam.x; // 화면의 중앙으로부터, 어디까지 A를 띄울지
    float length     = max(g_VignetteParam.y, 1); // focusRange로부터, 어디까지 A와 B를 0~1로 보간할지
    float lerpValue  = max(0.0f, min(1.0f, g_VignetteParam.z)); // B가 될 Lerp의 최댓값

    float x = (In.vTexcoord.x - 0.5f) * g_Viewport.x;
    float y = (In.vTexcoord.y - 0.5f) * g_Viewport.y;

    float ratio   = pow(g_Viewport.x / g_Viewport.y, 2.0f);
    float ellipse = pow(pow(x, 2.0f) + pow(y, 2.0f) * ratio, 0.5f);

    float t = saturate((ellipse - focusRange) / length) * lerpValue;
    Out.vColor = lerp(A, B, t);
    return Out;
}

technique11 DefaultTechnique
{
    pass Debug_RT
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }

    pass Deferred
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN_DEFERRED();
    }

    pass BlurX
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN_BLUR_X();
    }

    pass BlurY
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN_BLUR_Y();
    }

    pass BackBuffer
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_BACKCOPY();
    }

    pass WeightedBlend
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_AlphaBlend, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_WEIGHTED_BLEND();
    }

    pass ShadowComposite
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_SHADOW();
    }

    pass DepthShadowLerp
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_DEPTH_SHADOW_LERP();
    }

    pass SkillMaskLerp
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_SKILL_MASK_LERP();
    }

    pass Dimmed
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_DIMMED();
    }

    // A와 B를 섞되, 화면의 중앙은 A, 화면의 외곽은 B를 보여주기
    pass VignetteLerp
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_VIGNETTE();
    }

    pass DrawTexture
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_AlphaBlend, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }
}
