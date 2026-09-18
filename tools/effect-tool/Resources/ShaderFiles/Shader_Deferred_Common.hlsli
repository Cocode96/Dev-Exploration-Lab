#ifndef SHADER_DEFERRED_COMMON_HLSLI
#define SHADER_DEFERRED_COMMON_HLSLI

// 풀스크린 쿼드 변환 행렬 (Bind_DefaultMatrix 로 업데이트)
cbuffer CB_Transform : register(b0)
{
    matrix g_WorldMatrix;
    matrix g_ViewMatrix;
    matrix g_ProjMatrix;
}

// 카메라 공간 역변환 (라이트/디퍼드 패스 공통)
cbuffer CB_Camera : register(b1)
{
    matrix g_ViewMatrixInv;
    matrix g_ProjMatrixInv;
    vector g_vCamPosition;
}

// 라이팅 계산에 쓰이는 재질 기본값 (C++ 에서 별도 업데이트 없음 — FX11 기본값 유지)
cbuffer CB_Material : register(b4)
{
    /* 모든 픽셀들이 이 하나 벡터의 재질정보를 이용하는 것이다. */
    vector g_vMtrlAmbient  = vector(1.f, 1.f, 1.f, 1.f);
    vector g_vMtrlSpecular = vector(0.05f.xxxx);
}

struct VS_IN
{
    float3 vPosition : POSITION;
    float2 vTexcoord : TEXCOORD0;
};

struct VS_OUT
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
};

struct PS_IN
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
};

#endif
