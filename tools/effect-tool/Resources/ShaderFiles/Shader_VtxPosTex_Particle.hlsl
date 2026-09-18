#include "Engine_Shader_Defines.hlsli"

matrix      g_WorldMatrix, g_ViewMatrix, g_ProjMatrix;
Texture2D   g_DiffuseTexture;


struct VS_IN
{
    float3  vPosition : POSITION;
    float2  vTexcoord : TEXCOORD0;

    float4  vRight: TEXCOORD1;
    float4  vUp : TEXCOORD2;
    float4  vLook : TEXCOORD3;
    float4  vTranslation : TEXCOORD4;

    float   fSpeed : TEXCOORD5;
    float2  vLifeTime : TEXCOORD6;
};

struct VS_OUT
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
    float fSpeed : TEXCOORD1;
    float2 vLifeTime : TEXCOORD2;
};

// 리턴값 VS_MAIN(float3 vPosition : POSITION, float2 vTexcoord : TEXCOORD0)
VS_OUT VS_MAIN(VS_IN In)
{
    /* 기타 변환들을 수행한다.*/
    VS_OUT Out = (VS_OUT)0;

    matrix matWV, matWVP;

    matWV = mul(g_WorldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    float4x4 TransformMatrix = float4x4(In.vRight, In.vUp, In.vLook, In.vTranslation);

    float4   vPosition = mul(vector(In.vPosition, 1.f), TransformMatrix);

    Out.vPosition = mul(vPosition, matWVP);
    Out.vTexcoord = In.vTexcoord;
    Out.fSpeed = In.fSpeed;
    Out.vLifeTime = In.vLifeTime;

    return Out;
}

struct PS_IN
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
    float fSpeed : TEXCOORD1;
    float2 vLifeTime : TEXCOORD2;
};

struct PS_OUT
{
    vector vColor : SV_TARGET0;
};


PS_OUT PS_MAIN(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    Out.vColor = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);

    Out.vColor.r = Out.vColor.r * (In.vLifeTime.x - In.vLifeTime.y);
    Out.vColor.a = Out.vColor.a * (In.vLifeTime.x - In.vLifeTime.y);

    if (Out.vColor.a < 0.1f)
        discard;

    return Out;
}

technique11 DefaultTechnique
{
    pass DefaultPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }


}
