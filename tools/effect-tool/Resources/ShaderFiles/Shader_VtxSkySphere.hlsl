#include "Engine_Shader_Defines.hlsli"

matrix      g_WorldMatrix, g_ViewMatrix, g_ProjMatrix;
Texture2D g_DiffuseTexture;

float4 g_vSkyColor1_Up;
float4 g_vSkyColor1_Down;
float4 g_vSkyColor2_Up;
float4 g_vSkyColor2_Down;
float g_fSkyColorFactor;

    // 파란하늘 파란하늘꿈이 드리운 푸른 언덕에
    //float4 lightColor1 = { 0.72f, 0.85f, 0.96f, 1};
    //float4 lightColor2 = { 0.8f, 0.9f, 0.97f, 1};

    // 노란하늘
    //float4 lightColor1 = { 0.97f, 0.87f, 0.66f, 1 };
    //float4 lightColor2 = { 0.93f, 0.80f, 0.55f, 1 };

    // 연분홍 라벤더
    //float4 lightColor1 = { 0.90f, 0.75f, 0.78f, 1 };
    //float4 lightColor2 = { 0.95f, 0.70f, 0.65f, 1 };

    // 밤하늘
    //float4 lightColor1 = { 0.12f, 0.22f, 0.40f, 1 };
    //float4 lightColor2 = { 0.20f, 0.35f, 0.55f, 1 };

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
    float2 vTexcoord : TEXCOORD0;
};

// 리턴값 VS_MAIN(float3 vPosition : POSITION, float2 vTexcoord : TEXCOORD0)
VS_OUT VS_MAIN(VS_IN In)
{
    /* 기타 변환들을 수행한다.*/
    VS_OUT Out = (VS_OUT)0;

    matrix matWV, matWVP;

    matWV = mul(g_WorldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    Out.vPosition = mul(vector(In.vPosition, 1.f), matWVP);
    Out.vTexcoord = In.vTexcoord;

    return Out;
}

struct PS_IN
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
};

struct PS_OUT
{
    vector vColor : SV_TARGET0;
};


PS_OUT PS_MAIN(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float t = abs(0.5f - In.vTexcoord.y) * 2.0f;
    float4 color1 = lerp(g_vSkyColor1_Up, g_vSkyColor1_Down, t); // up 과 down 간 보간
    float4 color2 = lerp(g_vSkyColor2_Up, g_vSkyColor2_Down, t);
    Out.vColor = lerp(color1, color2, g_fSkyColorFactor); // next time 과의 보간

    return Out;
}


technique11 DefaultTechnique
{
    pass DefaultSkyPass
    {
        SetRasterizerState(RS_Cull_None);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }


}
