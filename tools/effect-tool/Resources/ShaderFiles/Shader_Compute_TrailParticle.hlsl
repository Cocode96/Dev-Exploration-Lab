#include "Engine_Shader_Defines.hlsli"

uint g_iInstanceCount;
float g_fDeltaTime;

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

cbuffer CB_NewTrail : register(b1)
{
    float4x4 g_NewPositionMatrix;

    float4 g_vStartColor;
    float4 g_vEndColor;

    float2 g_vSize;
    float g_fMaxLifetime;

    float g_fWidthFadeCurve;
    float g_fAlphaFadeCurve;

    int g_frameCount;
    bool g_bIsLoop;
};

RWStructuredBuffer<TRAIL_PARTICLE_ATTRIBUTE> g_InstanceBuffer : register(u0);

[numthreads(256, 1, 1)]
void CS_MAIN(uint3 DTid : SV_DispatchThreadID)
{
    uint idx = DTid.x;

    if (idx >= g_iInstanceCount)
        return;

    if (-1 == g_frameCount)
    {
        TRAIL_PARTICLE_ATTRIBUTE init;
        init.vPosition = g_NewPositionMatrix[3].xyz;
        init.vForward = normalize(g_NewPositionMatrix[2].xyz);
        init.fAge = 0.0f;
        init.fLifeRatio = 0.0f;
        init.fWidth = lerp(g_vSize.x, g_vSize.y, 0.0f);
        init.fColor = lerp(g_vStartColor, g_vEndColor, 0.0f);
        init.uTrailID = idx;
        init.uIsHead = (idx == 0);

        g_InstanceBuffer[idx] = init;
        return;
    }


    if (idx == g_frameCount)
    {
        TRAIL_PARTICLE_ATTRIBUTE newAttr;

        newAttr.vPosition = g_NewPositionMatrix[3].xyz;
        newAttr.vForward = normalize(g_NewPositionMatrix[2].xyz); // forward 방향

        newAttr.fAge = 0.0f;
        newAttr.fLifeRatio = 0.0f;

        newAttr.fWidth = lerp(g_vSize.x, g_vSize.y, 0.0f);
        newAttr.fColor = lerp(g_vStartColor, g_vEndColor, 0.0f);

        newAttr.uTrailID = 0;
        newAttr.uIsHead = 1;

        g_InstanceBuffer[idx] = newAttr;
    }
    else
    {
        TRAIL_PARTICLE_ATTRIBUTE seg = g_InstanceBuffer[idx];

        seg.fAge += g_fDeltaTime;
        seg.fLifeRatio = saturate(seg.uTrailID / (float) g_iInstanceCount);

        seg.fWidth = lerp(g_vSize.x, g_vSize.y, seg.fLifeRatio);
        seg.fColor = lerp(g_vStartColor, g_vEndColor, seg.fLifeRatio);

        seg.uTrailID += 1;
        seg.uIsHead = 0;

        g_InstanceBuffer[idx] = seg;
    }
}

technique11 DefaultTechnique
{
    pass TrailDefualt
    {
        ComputeShader = compile cs_5_0 CS_MAIN();
    }
}
