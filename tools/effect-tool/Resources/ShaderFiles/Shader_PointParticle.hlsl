#include "Engine_Shader_Defines.hlsli"

matrix g_WorldMatrix;
matrix g_ViewMatrix;
matrix g_ProjMatrix;
vector g_vCamPosition;
Texture2D g_DiffuseTexture;

int g_iSpriteMaxX;
int g_iSpriteMaxY;

float2 g_UVOffset;
float2 g_UVScale;

// 0 이면 블룸이펙트 칼라 rgb 안씀
// 1 이면 블룸 이펙트의 칼라 rgb만씀
// 중간이면 섞임
// strength 0~1 사이로 조정 가능
float4 g_BloomColor; // Bloom 효과 색상
float g_BloomStrength; // Bloom 효과 강도

float g_EmissiveStrength;

// StructuredBuffer로부터 인스턴스 속성 받아오기
struct POINT_PARTICLE_ATTRIBUTE
{
    float3 position; // 위치
    float3 velocity; // 방향 + 속도
    float3 acceleration; // 중력 등 가속

    float4 startColor; // 시작 색상
    float4 endColor; // 종료 색상

    float2 startSize; // 시작 크기
    float2 endSize; // 종료 크기

    float lifetime; // 현재 수명
    float maxLifetime; // 최대 수명

    float speed; // 속도 (velocity 대신 사용할 경우)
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

uint HashUint(uint x)
{
    x ^= x >> 17;
    x *= 0xed5ad4bbU;
    x ^= x >> 11;
    x *= 0xac4c1b51U;
    x ^= x >> 15;
    x *= 0x31848babU;
    x ^= x >> 14;
    return x;
}

StructuredBuffer<POINT_PARTICLE_ATTRIBUTE> gInstanceBuffer : register(t0);

struct VS_IN
{
    float3 vPosition : POSITION; // 항상 (0,0,0)인 포인트 하나
};

struct VS_OUT
{
    float4 vWorldPos : POSITION;
    float2 fSize : PSIZE;
    float2 vLifeTime : TEXCOORD0;
    float4 vColor : COLOR0;
};

VS_OUT VS_MAIN(VS_IN In, uint instanceID : SV_InstanceID)
{
    VS_OUT Out;

    POINT_PARTICLE_ATTRIBUTE particle = gInstanceBuffer[instanceID];

    float lifeRatio = saturate(particle.lifetime / max(particle.maxLifetime, 0.0001));

    // 보간된 사이즈/컬러 계산
    float2 size = lerp(particle.startSize, particle.endSize, lifeRatio);
    float4 color = lerp(particle.startColor, particle.endColor, lifeRatio);

    Out.vWorldPos = mul(float4(particle.position, 1.f), g_WorldMatrix);
    Out.fSize = size;
    Out.vLifeTime = float2(particle.lifetime, particle.maxLifetime);
    Out.vColor = color; // 알파는 1 고정 (필요 시 따로 관리)

    return Out;
}

VS_OUT VS_ORTHO(VS_IN In, uint instanceID : SV_InstanceID)
{
    VS_OUT Out;

    POINT_PARTICLE_ATTRIBUTE particle = gInstanceBuffer[instanceID];

    float lifeRatio = saturate(particle.lifetime / max(particle.maxLifetime, 0.0001));

    // 보간된 사이즈/컬러 계산
    float2 size = lerp(particle.startSize, particle.endSize, lifeRatio);
    float4 color = lerp(particle.startColor, particle.endColor, lifeRatio);

    particle.position.xy = g_WorldMatrix._41_42; // 월드 매트릭스의 위치 오프셋 적용
    Out.vWorldPos = float4(particle.position, 1.f);
    Out.fSize = size;
    Out.vLifeTime = float2(particle.lifetime, particle.maxLifetime);
    Out.vColor = color; // 알파는 1 고정 (필요 시 따로 관리)

    return Out;
}

struct GS_IN
{
    float4 vWorldPos : POSITION;
    float2 fSize : PSIZE;
    float2 vLifeTime : TEXCOORD0;
    float4 vColor : COLOR0;
};

struct GS_OUT
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
    float2 vLifeTime : TEXCOORD1;
    float4 vColor : COLOR0;
};

[maxvertexcount(6)]
void GS_MAIN(point GS_IN In[1], inout TriangleStream<GS_OUT> OutStream)
{
    GS_OUT Out[4];

    float3 vLook = normalize(g_vCamPosition.xyz - In[0].vWorldPos.xyz);
    float3 vRight = normalize(cross(float3(0, 1, 0), vLook)) * In[0].fSize.x * 0.5f;
    float3 vUp = normalize(cross(vLook, vRight)) * In[0].fSize.y * 0.5f;

    float4 worldPos = In[0].vWorldPos;

    matrix matVP = mul(g_ViewMatrix, g_ProjMatrix);

    float3 corners[4] =
    {
        worldPos.xyz + vRight + vUp,
        worldPos.xyz - vRight + vUp,
        worldPos.xyz - vRight - vUp,
        worldPos.xyz + vRight - vUp
    };

    float2 uvs[4] =
    {
        float2(0, 0), float2(1, 0), float2(1, 1), float2(0, 1)
    };

    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        Out[i].vPosition = mul(float4(corners[i], 1), matVP);

    // 여기서 오프셋 + 스케일 적용
        Out[i].vTexcoord = g_UVOffset + uvs[i] * g_UVScale;

        Out[i].vLifeTime = In[0].vLifeTime;
        Out[i].vColor = In[0].vColor;
    }

    OutStream.Append(Out[0]);
    OutStream.Append(Out[1]);
    OutStream.Append(Out[2]);
    OutStream.RestartStrip();
    OutStream.Append(Out[0]);
    OutStream.Append(Out[2]);
    OutStream.Append(Out[3]);
    OutStream.RestartStrip();
}

[maxvertexcount(6)]
void GS_YAxisBillboard(point GS_IN In[1], inout TriangleStream<GS_OUT> OutStream)
{
    GS_OUT Out[4];

    float4 worldPos = In[0].vWorldPos;
    float sizeX = In[0].fSize.x * 0.5f;
    float sizeY = In[0].fSize.y * 0.5f;

    // Y축 고정 → 카메라 방향의 XZ 성분만 사용
    float3 toCam = g_vCamPosition.xyz - worldPos.xyz;
    toCam.y = 0.0f; // Y 제거 (수평 회전만)
    float3 vLook = normalize(toCam);

    float3 vRight = normalize(cross(float3(0, 1, 0), vLook)) * sizeX;
    float3 vUp = float3(0, 1, 0) * sizeY; // 항상 위쪽으로 고정된 Up

    matrix matVP = mul(g_ViewMatrix, g_ProjMatrix);

    float3 corners[4] =
    {
        worldPos.xyz + vRight + vUp,
        worldPos.xyz - vRight + vUp,
        worldPos.xyz - vRight - vUp,
        worldPos.xyz + vRight - vUp
    };

    float2 uvs[4] =
    {
        float2(0, 0), float2(1, 0), float2(1, 1), float2(0, 1)
    };

    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        Out[i].vPosition = mul(float4(corners[i], 1), matVP);
        Out[i].vTexcoord = g_UVOffset + uvs[i] * g_UVScale;
        Out[i].vLifeTime = In[0].vLifeTime;
        Out[i].vColor = In[0].vColor;
    }

    OutStream.Append(Out[0]);
    OutStream.Append(Out[1]);
    OutStream.Append(Out[2]);
    OutStream.RestartStrip();
    OutStream.Append(Out[0]);
    OutStream.Append(Out[2]);
    OutStream.Append(Out[3]);
    OutStream.RestartStrip();
}

[maxvertexcount(6)]
void GS_ORTHO_BILLBOARD(point GS_IN In[1], inout TriangleStream<GS_OUT> OutStream)
{
    GS_OUT Out[4];

    float4 worldPos = In[0].vWorldPos;
    float sizeX = In[0].fSize.x * 0.5f;
    float sizeY = In[0].fSize.y * 0.5f;

    float3 vRight = float3(-1, 0, 0) * sizeX;
    float3 vUp = float3(0, 1, 0) * sizeY;

    matrix matVP = mul(g_ViewMatrix, g_ProjMatrix);

    float3 corners[4] =
    {
        worldPos.xyz + vRight + vUp, // 0: 좌상단
        worldPos.xyz - vRight + vUp, // 1: 우상단
        worldPos.xyz - vRight - vUp, // 2: 우하단
        worldPos.xyz + vRight - vUp // 3: 좌하단
    };

    float2 uvs[4] =
    {
        float2(0, 0), // 좌상단
        float2(1, 0), // 우상단
        float2(1, 1), // 우하단
        float2(0, 1) // 좌하단
    };

    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        Out[i].vPosition = mul(float4(corners[i], 1.0f), matVP);
        Out[i].vTexcoord = g_UVOffset + uvs[i] * g_UVScale;
        Out[i].vLifeTime = In[0].vLifeTime;
        Out[i].vColor = In[0].vColor;
    }

    // Z- 기준 시계 방향 출력
    OutStream.Append(Out[0]); // 좌상단
    OutStream.Append(Out[1]); // 우하단
    OutStream.Append(Out[2]); // 우상단
    OutStream.RestartStrip();

    OutStream.Append(Out[0]); // 좌상단
    OutStream.Append(Out[2]); // 좌하단
    OutStream.Append(Out[3]); // 우하단
    OutStream.RestartStrip();
}

struct PS_IN
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
    float2 vLifeTime : TEXCOORD1;
    float4 vColor : COLOR0;
};

struct PS_OUT
{
    float4 AccColor : SV_TARGET0;
    float AccWeight : SV_TARGET1; // R16_FLOAT  (R채널 하나)
    float4 vEffectColor : SV_TARGET2; // 효과 색상
    float fStrength : SV_TARGET3; // 효과 색상
};

PS_OUT PS_MAIN(PS_IN In)
{
    PS_OUT Out;

    // 파티클 수명 체크
    if (In.vLifeTime.x >= In.vLifeTime.y)
        discard;

    float4 texColor = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);

    float fade = saturate(1.0 - In.vLifeTime.x / In.vLifeTime.y);
    texColor.rgb *= In.vColor.rgb;
    texColor.a *= In.vColor.a; // * fade; // 알파를 컬러에 포함하지 않았다면 여기선 fade만 곱함

    if (texColor.a < 0.1f)
        discard;

    float z_ndc = 1.0f - saturate(In.vPosition.z / In.vPosition.w);
    float weight = CalcWeight(texColor.a, z_ndc);

    // MRT 누적
    Out.AccColor = float4(texColor.rgb * texColor.a * weight, texColor.a);

    float3 emissiveColor = texColor.rgb * g_EmissiveStrength;
    Out.AccColor.rgb += emissiveColor * weight;

    Out.AccWeight = texColor.a * weight;

    Out.vEffectColor = g_BloomColor; // Bloom 효과 색상
    Out.fStrength = g_BloomStrength; // Bloom 효과 강도

    float alpha = texColor.a; // 최종 알파 계산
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

    // 밝기 기반 마스킹
    float luminance = dot(texColor.rgb, float3(0.299, 0.587, 0.114));
    if (luminance < 0.1f)
        discard;

    // 원래 RGB 살리되, 틴트 색상 곱함
    texColor.rgb *= In.vColor.rgb;
    texColor.a *= In.vColor.a;

    if (texColor.a <= 0.01f)
        discard;

    // WBOIT weight
    float z_ndc = 1.0f - saturate(In.vPosition.z / In.vPosition.w);
    float weight = CalcWeight(texColor.a, z_ndc);

    Out.AccColor = float4(texColor.rgb * texColor.a * weight, texColor.a);

    float3 emissiveColor = texColor.rgb * g_EmissiveStrength;
    Out.AccColor.rgb += emissiveColor * weight;

    Out.AccWeight = texColor.a * weight;

    Out.vEffectColor = g_BloomColor; // Bloom 효과 색상
    Out.fStrength = g_BloomStrength; // Bloom 효과 강도

    float alpha = texColor.a; // 최종 알파 계산
    if (alpha < 0.01f)
    {
        Out.vEffectColor = float4(0.f, 0.f, 0.f, 0.f);
        Out.fStrength = 0.f;
    }

    return Out;
}


PS_OUT PS_RGBWithGrayscaleDiscard(PS_IN In)
{
    PS_OUT Out;

    // 파티클 수명 체크
    if (In.vLifeTime.x >= In.vLifeTime.y)
        discard;

    float4 texColor = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);

    // 밝기 기반 알파 마스킹
    float luminance = dot(texColor.rgb, float3(0.299, 0.587, 0.114));
    float threshold = 0.10; // 커트 구간
    float visibility = saturate((luminance - threshold) / (1.0 - threshold));
    texColor.a *= visibility;
    if (texColor.a <= 0.01f)
        discard;

    // HSV→RGB : 수명으로 H 변화 (무지개)
    float hue = frac(In.vLifeTime.x / In.vLifeTime.y); // 0‥1
    float3 rainbow = HSVtoRGB(hue, 1.0, 1.0);
    texColor.rgb = rainbow;
    texColor.rgb *= In.vColor.rgb;
    texColor.a *= In.vColor.a;

    // weight 계산 (공용 함수)
    float z_ndc = 1.0f - saturate(In.vPosition.z / In.vPosition.w);
    float weight = CalcWeight(texColor.a, z_ndc); // α-커브 × 깊이-커브

    // MRT 누적
    Out.AccColor = float4(texColor.rgb * texColor.a * weight, texColor.a);
    float3 emissiveColor = texColor.rgb * g_EmissiveStrength;
    Out.AccColor.rgb += emissiveColor * weight;

    Out.AccWeight = texColor.a * weight;

    Out.vEffectColor = g_BloomColor; // Bloom 효과 색상
    Out.fStrength = g_BloomStrength; // Bloom 효과 강도

    float alpha = texColor.a; // 최종 알파 계산
    if (alpha < 0.01f)
    {
        Out.vEffectColor = float4(0.f, 0.f, 0.f, 0.f);
        Out.fStrength = 0.f;
    }

    return Out;
}

float4 PS_AlphaBlend(PS_IN In) : SV_Target0
{
    if (In.vLifeTime.x >= In.vLifeTime.y)
        discard;

    float4 texColor = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);
    texColor.rgb *= In.vColor.rgb;
    texColor.a   *= In.vColor.a;

    if (texColor.a < 0.01f)
        discard;

    float3 emissive = texColor.rgb * g_EmissiveStrength;
    return float4(texColor.rgb + emissive, texColor.a);
}

float4 PS_GrayscaleDiscard_AlphaBlend(PS_IN In) : SV_Target0
{
    if (In.vLifeTime.x >= In.vLifeTime.y)
        discard;

    float4 texColor = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);

    float luminance = dot(texColor.rgb, float3(0.299, 0.587, 0.114));
    if (luminance < 0.1f)
        discard;

    texColor.rgb *= In.vColor.rgb;
    texColor.a   *= In.vColor.a;

    if (texColor.a <= 0.01f)
        discard;

    float3 emissive = texColor.rgb * g_EmissiveStrength;
    return float4(texColor.rgb + emissive, texColor.a);
}

technique11 DefaultTechnique
{
    pass DefaultPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = compile gs_5_0 GS_MAIN();
        PixelShader = compile ps_5_0 PS_MAIN();
    }

    pass GrayscaleDiscardPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = compile gs_5_0 GS_MAIN();
        PixelShader = compile ps_5_0 PS_GRAYSCALE_DISCARD(); // 전용 패스
    }

    pass RGBWithGrayscaleDiscardPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = compile gs_5_0 GS_MAIN();
        PixelShader = compile ps_5_0 PS_RGBWithGrayscaleDiscard();
    }

    pass YAxisBillboardPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = compile gs_5_0 GS_YAxisBillboard();
        PixelShader = compile ps_5_0 PS_MAIN();
    }

    pass YAxisBillboardGrayscaleDiscardPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = compile gs_5_0 GS_YAxisBillboard();
        PixelShader = compile ps_5_0 PS_GRAYSCALE_DISCARD(); // 전용 패스
    }

    pass YAxisBillboardRGBWithGrayscaleDiscardPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = compile gs_5_0 GS_YAxisBillboard();
        PixelShader = compile ps_5_0 PS_RGBWithGrayscaleDiscard();
    }

    pass OrthoBillboardPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_ORTHO();
        GeometryShader = compile gs_5_0 GS_ORTHO_BILLBOARD();
        PixelShader = compile ps_5_0 PS_MAIN();
    }

    pass OrthoBillboardGrayscaleDiscardPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_ORTHO();
        GeometryShader = compile gs_5_0 GS_ORTHO_BILLBOARD();
        PixelShader = compile ps_5_0 PS_GRAYSCALE_DISCARD(); // 전용 패스
    }

    pass OrthoBillboardRGBWithGrayscaleDiscardPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_ORTHO();
        GeometryShader = compile gs_5_0 GS_ORTHO_BILLBOARD();
        PixelShader = compile ps_5_0 PS_RGBWithGrayscaleDiscard();
    }

    pass OrthoBillboardNoParentPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = compile gs_5_0 GS_ORTHO_BILLBOARD();
        PixelShader = compile ps_5_0 PS_MAIN();
    }

    pass OrthoBillboardGrayscaleDiscardNoParentPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = compile gs_5_0 GS_ORTHO_BILLBOARD();
        PixelShader = compile ps_5_0 PS_GRAYSCALE_DISCARD(); // 전용 패스
    }

    pass OrthoBillboardRGBWithGrayscaleDiscardNoParentPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_WBOIT, 0);
        SetBlendState(BS_WBOIT, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = compile gs_5_0 GS_ORTHO_BILLBOARD();
        PixelShader = compile ps_5_0 PS_RGBWithGrayscaleDiscard();
    }

    // pass 12
    pass OrthoBillboardGrayscaleDiscardAlphaBlendPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_NoWrite, 0);
        SetBlendState(BS_AlphaBlend, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_ORTHO();
        GeometryShader = compile gs_5_0 GS_ORTHO_BILLBOARD();
        PixelShader = compile ps_5_0 PS_GrayscaleDiscard_AlphaBlend();
    }

    // pass 13
    pass OrthoBillboardAlphaBlendPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_NoWrite, 0);
        SetBlendState(BS_AlphaBlend, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_ORTHO();
        GeometryShader = compile gs_5_0 GS_ORTHO_BILLBOARD();
        PixelShader = compile ps_5_0 PS_AlphaBlend();
    }
}
