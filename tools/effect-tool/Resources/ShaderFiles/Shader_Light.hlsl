#include "Engine_Shader_Defines.hlsli"
#include "Shader_Deferred_Common.hlsli"

// 라이트 파라미터 (라이트 오브젝트가 드로우콜마다 업데이트)
cbuffer CB_Light : register(b3)
{
    vector g_vLightDir;
    vector g_vLightPos;
    float  g_fLightRange;
    float  g_fLightFirstRange;
    float2 _pad_light;
    vector g_vLightDiffuse;
    vector g_vLightAmbient;
    vector g_vLightSpecular;
    vector g_vLightSecondDiffuse;
    //vector g_vLightThirdDiffuse;
}

Texture2D g_NormalTexture;
Texture2D g_DepthTexture;

VS_OUT VS_MAIN_LIGHT(VS_IN In)
{
    VS_OUT Out = (VS_OUT)0;

    matrix matWV, matWVP;

    matWV  = mul(g_WorldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    Out.vPosition = mul(vector(In.vPosition, 1.f), matWVP);
    Out.vTexcoord = In.vTexcoord;

    return Out;
}

struct PS_OUT_LIGHT
{
    vector vShade    : SV_TARGET0;
    vector vSpecular : SV_TARGET1;
    vector vRim      : SV_TARGET2;
};

struct PS_OUT_POINTLIGHT
{
    vector vShade    : SV_TARGET0;
    vector vSpecular : SV_TARGET1;
};

PS_OUT_LIGHT PS_MAIN_LIGHT_DIRECTIONAL(PS_IN In)
{
    PS_OUT_LIGHT Out = (PS_OUT_LIGHT) 0;

    /* 0 ~ 1 -> -1 ~ 1 */
    vector vNormalDesc = g_NormalTexture.Sample(g_LinearSampler, In.vTexcoord);
    vector vNormal = float4(vNormalDesc.xyz * 2.f - 1.f, 0.f);

    // 기존 코드
    //float fShade = max(dot(normalize(g_vLightDir) * -1.f, vNormal), 0.f);
    //Out.vShade = g_vLightDiffuse * saturate(fShade + (g_vLightAmbient * g_vMtrlAmbient));
    float fShade = max(dot(normalize(-g_vLightDir), vNormal), 0.0f) * g_vLightDiffuse.a;
    float threshold = 0.5f;
    float softness  = 0.1f;

    float lowEdge  = threshold - softness;
    float highEdge = threshold + softness;

    float edge        = smoothstep(lowEdge, highEdge, fShade);
    float brightedShade = min(edge + 0.9f, 1.0f);

    float3 finalColor = g_vLightDiffuse * brightedShade;
    Out.vShade = float4(finalColor, 1.0f);

    vector vDepthDesc = g_DepthTexture.Sample(g_LinearSampler, In.vTexcoord);
    float fViewZ = vDepthDesc.y * 500.f;

    vector vWorldPos;
    /* 월드위치 * 뷰행렬 * 투영행렬 / w */
    vWorldPos.x = In.vTexcoord.x * 2.f - 1.f;
    vWorldPos.y = In.vTexcoord.y * -2.f + 1.f;
    vWorldPos.z = vDepthDesc.x;
    vWorldPos.w = 1.f;
    /* 월드위치 * 뷰행렬 * 투영행렬 */
    vWorldPos *= fViewZ;
    /* 월드위치 * 뷰행렬 */
    vWorldPos = mul(vWorldPos, g_ProjMatrixInv);
    /* 월드위치 */
    vWorldPos = mul(vWorldPos, g_ViewMatrixInv);

    vector vLook    = vWorldPos - g_vCamPosition;
    vector vReflect = reflect(normalize(g_vLightDir), vNormal);
    float fSpecular = pow(max(dot(normalize(vLook) * -1.f, normalize(vReflect)), 0.f), 50.f);
    Out.vSpecular = (g_vLightSpecular * g_vMtrlSpecular) * fSpecular * g_vLightSpecular.a;

    float3 normal   = normalize(vNormal.xyz);
    float3 viewDir  = normalize(g_vCamPosition.rgb - vWorldPos.xyz);
    float3 lightDir = normalize(-g_vLightDir);

    float rim     = 1.0f - dot(normal, viewDir);
    float edgeStep = 0.85f;
    float rimEdge = step(edgeStep, rim);

    float lightAmount = saturate(dot(normal, lightDir));

    float3 darkRimColor   = float3(0.1, 0.1, 0.1);
    float3 brightRimColor = float3(g_vLightSpecular.rgb);
    float3 rimColor       = lerp(darkRimColor, brightRimColor, lightAmount);

    float darkEdge   = 0.4f;
    float brightEdge = 0.8f;
    rimEdge = rimEdge * lerp(darkEdge, brightEdge, lightAmount);

    Out.vRim = float4(rimColor.rgb, rimEdge);

    return Out;
}

PS_OUT_POINTLIGHT PS_MAIN_LIGHT_POINT_Original(PS_IN In)
{
    PS_OUT_POINTLIGHT Out = (PS_OUT_POINTLIGHT) 0;

    /* 0 ~ 1 -> -1 ~ 1 */
    vector vNormalDesc = g_NormalTexture.Sample(g_LinearSampler, In.vTexcoord);
    vector vNormal = float4(vNormalDesc.xyz * 2.f - 1.f, 0.f);

    vector vDepthDesc = g_DepthTexture.Sample(g_LinearSampler, In.vTexcoord);
    float fViewZ = vDepthDesc.y * 500.f;

    vector vWorldPos;
    /* 월드위치 * 뷰행렬 * 투영행렬 / w */
    vWorldPos.x = In.vTexcoord.x * 2.f - 1.f;
    vWorldPos.y = In.vTexcoord.y * -2.f + 1.f;
    vWorldPos.z = vDepthDesc.x;
    vWorldPos.w = 1.f;
    /* 월드위치 * 뷰행렬 * 투영행렬 */
    vWorldPos *= fViewZ;
    /* 월드위치 * 뷰행렬 */
    vWorldPos = mul(vWorldPos, g_ProjMatrixInv);
    /* 월드위치 */
    vWorldPos = mul(vWorldPos, g_ViewMatrixInv);

    vector vLightDir = vWorldPos - g_vLightPos;
    float fAtt = max((g_fLightRange - length(vLightDir)), 0.f) / g_fLightRange;

    float fShade = max(dot(normalize(vLightDir) * -1.f, vNormal), 0.f);
    Out.vShade = g_vLightDiffuse * saturate(fShade + (g_vLightAmbient * g_vMtrlAmbient)) * fAtt;

    vector vReflect = reflect(normalize(vLightDir), vNormal);
    vector vLook    = vWorldPos - g_vCamPosition;
    float fSpecular = pow(max(dot(normalize(vLook) * -1.f, normalize(vReflect)), 0.f), 30.f);
    Out.vSpecular = (g_vLightSpecular * g_vMtrlSpecular) * fSpecular * fAtt;

    return Out;
}

static float EaseInOutExpo(float value)
{
    float t = saturate(value);
    return t < 0.5 ? pow(2.f, 20.f * t - 10.f) / 2.f : (2.f - pow(2.f, -20.f * t + 10.f)) * 0.5f;
}

PS_OUT_POINTLIGHT PS_MAIN_LIGHT_POINT(PS_IN In)
{
    PS_OUT_POINTLIGHT Out = (PS_OUT_POINTLIGHT) 0;

    /* 0 ~ 1 -> -1 ~ 1 */
    vector vNormalDesc = g_NormalTexture.Sample(g_LinearSampler, In.vTexcoord);
    vector vNormal = float4(vNormalDesc.xyz * 2.f - 1.f, 0.f);

    vector vDepthDesc = g_DepthTexture.Sample(g_LinearSampler, In.vTexcoord);
    float fViewZ = vDepthDesc.y * 500.f;

    vector vWorldPos;
    /* 월드위치 * 뷰행렬 * 투영행렬 / w */
    vWorldPos.x = In.vTexcoord.x * 2.f - 1.f;
    vWorldPos.y = In.vTexcoord.y * -2.f + 1.f;
    vWorldPos.z = vDepthDesc.x;
    vWorldPos.w = 1.f;
    /* 월드위치 * 뷰행렬 * 투영행렬 */
    vWorldPos *= fViewZ;
    /* 월드위치 * 뷰행렬 */
    vWorldPos = mul(vWorldPos, g_ProjMatrixInv);
    /* 월드위치 */
    vWorldPos = mul(vWorldPos, g_ViewMatrixInv);

    vector vLightDir = vWorldPos - g_vLightPos;
    float fAtt = max((g_fLightRange - length(vLightDir)), 0.f) / g_fLightRange;
    //fAtt = EaseInOutExpo(fAtt);
    //if (fAtt < 0.1f) fAtt = 0.0f;
    //else if (fAtt > 0.9f) fAtt = 1.0f;

    vector lightDiffuse;
    float fLightRange = min(g_fLightFirstRange, 0.89f);
    if (fAtt > fLightRange + 0.1f)
        lightDiffuse = g_vLightDiffuse;
    else if (fAtt < fLightRange)
        lightDiffuse = g_vLightSecondDiffuse;
    else
    {
        float value = (fAtt - fLightRange) * 10.0f;
        //lightDiffuse = g_vLightDiffuse * (1.0f - value) + g_vLightSecondDiffuse * value;
        lightDiffuse = g_vLightSecondDiffuse * (1.0f - value) + g_vLightDiffuse * value;
    }

    float fShade = max(dot(normalize(vLightDir) * -1.f, vNormal), 0.f);
    Out.vShade = lightDiffuse * saturate(fShade + (g_vLightAmbient * g_vMtrlAmbient)) * fAtt;

    vector vReflect = reflect(normalize(vLightDir), vNormal);
    vector vLook    = vWorldPos - g_vCamPosition;
    float fSpecular = pow(max(dot(normalize(vLook) * -1.f, normalize(vReflect)), 0.f), 30.f);
    Out.vSpecular = (g_vLightSpecular * g_vMtrlSpecular) * fSpecular * fAtt;

    return Out;
}

technique11 LightTechnique
{
    pass Light_Directional
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_One, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN_LIGHT();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN_LIGHT_DIRECTIONAL();
    }

    pass Light_Point
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_One, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN_LIGHT();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN_LIGHT_POINT_Original();
    }

    pass Light_Point_Part2
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_One, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN_LIGHT();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN_LIGHT_POINT();
    }
}
