#include "Engine_Shader_Defines.hlsli"
#define PI 3.14159265

matrix      g_WorldMatrix, g_ViewMatrix, g_ProjMatrix;
Texture2D g_DiffuseTexture : register(t0);


// 텍스처 관련 (feat.Uv 인덱스)
bool g_Texture_Filp_Horizontal; // 가로 뒤집기
float2 g_Texture_Division; // 외부에서 전달받을 텍스처를 균일하게 나눌 개수
float2 g_Texture_Index; // 외부에서 전달받을 실시간으로 변할 UV인덱스

// 시간 관련
float g_AccTime; // 외부에서 전달받을 누적 시간
float g_EscapeTime; // 외부에서 전달받을 탈출 시간

// 색상 관련
float g_AlphaValue; // 외부에서 전달받을 알파값
float g_Color_Value; // 외부에서 전달받을 컬러값(오로지 컬러이펙트 흰색을 위한 값)

float g_Texture_DivSizeX;
float g_Texture_DivSizeY;

float3 g_HueSaturation; // 등급별 색상을 정해줄 틴트컬러값

// 숨쉬는듯한 효과를 전역변수로 판단하여 사용
float g_BreathSpeed; // 기본값 3.0
float g_BreathIntensity; // 기본값 0.2
bool g_UseBreathEffect; // 숨쉬기 효과 사용 여부

// 그라데이션 하고싶은 UI 전용
float4 g_TopColor; // 상단 색상 (예: 빨강)
float4 g_BottomColor; // 하단 색상 (예: 노랑)

float g_FadeAlpha;
Texture2D g_UVTexture;
Texture2D g_YTexture;
// 마스크 전용 파라미터
Texture2D g_MaskTexture : register(t1);
// 전기 웨이브 형태
Texture2D g_WaveTexture : register(t2);
// 0.0 ~ 1.0 브레이크 채움 비율
float g_BreakRatio;
// 0.0 ~ 1.0 사이를 랩핑하며 흐르는 웨이브 UV 오프셋
float g_WaveOffset;
static const float3 LUMA = float3(0.3, 0.59, 0.11);
float2 g_Mask_Division;
float2 g_Mask_CurUvIndex;
float g_Mask_DivSizeX;
float g_Mask_DivSizeY;
float g_MaskScrollProgress;
float2 g_MaskOffset;
float g_MaskIntensity; // 전기 마스크 강도 (0~1)

// AgeBar전용
float g_MaskMaxY;
float g_MaskMinY;
float g_AgeRatio;

// 장비의 파츠별 색상을 정해 줄 컬러값
float4 g_DYE_ColorPart_0;
float4 g_DYE_ColorPart_1;
float4 g_DYE_ColorPart_2;
float4 g_DYE_ColorPart_3;

// PS_TextureDivision_Loop를 위한 변수들
bool g_bClicked;    // 클릭 상태 플래그
float g_ClickTime;  // 누적 시간 (초)
float g_BlinkSpeed; // 깜빡임 속도

//경험치
float g_ExpRatio;

// Status 키는 Face 용
Texture2D g_FaceTexture;
float2 g_FaceNormalizedCenter; // uv 상, face의 중점 (0~1 값). ex) 0.5, 0.5라면 중앙이 중심
float g_FaceExtent = 100.0f; // Face 에서 사용할 곳의 크기
float2 g_FaceViewport = { 1920, 1080 }; // Face 의 텍스쳐 자체 크기

// 미니맵 용
float       g_MiniMapScale;
float2      g_MiniMapOffset; // {u, v} 플레이어 UV


// 배율
float g_PanScaleX; // X축 전용
float g_PanScaleY; // Y축 전용

cbuffer MaskBounds : register(b1)
{
    // 흰색 영역의 UV 바운드 (0~1)
    float g_MaskMinX;
    float g_MaskMaxX;
};

float GetBreathFactor()
{
    if (!g_UseBreathEffect)
        return 1.0f;

    float s = sin(g_AccTime * g_BreathSpeed);

    return (1.0f - g_BreathIntensity) + g_BreathIntensity * s;
}

float GetLuminanceGlow(float3 rgb)
{
    return dot(rgb, float3(0.299, 0.587, 0.114));
}

// 외부에서 전달받은 인덱스를 해당 타일의 (x, y) 좌표
float2 Get_TextureXY(float2 fIndex, float2 fDivision)
{
    float2 fixedIndex = fIndex;

    // 가로 뒤집기를 전역변수로 판단하여 사용
    if (g_Texture_Filp_Horizontal)
        fixedIndex.x = fDivision.x - 1.0 - fixedIndex.x;

    return clamp(fixedIndex, float2(0, 0), fDivision - 1.0);
}

// 실제 UV 반환
float2 Get_TextureUV(float2 fBaseUV, float2 fTextureXY, float2 fDivision)
{
    float2 tileSizeUV = 1.0 / fDivision;

    float2 halfPixelUV = float2(0.5 / g_Texture_DivSizeX, 0.5 / g_Texture_DivSizeY);

    float2 uv = fBaseUV * tileSizeUV + fTextureXY * tileSizeUV;

    uv = uv * (1.0 - 2.0 * halfPixelUV) + halfPixelUV;

    if (g_Texture_Filp_Horizontal)
        uv.x = 1.0 - uv.x;

    return uv;
}

float2 Get_MaskUV(float2 baseUV, float2 tile, float2 division)
{
    float2 tileSizeUV = 1.0 / division;
    // mask 전용 half-pixel 보정
    float2 halfPixelUV = float2(0.5 / g_Mask_DivSizeX, 0.5 / g_Mask_DivSizeY);

    float2 uv = baseUV * tileSizeUV
              + tile * tileSizeUV;

    uv = uv * (1.0 - 2.0 * halfPixelUV)
       + halfPixelUV;

    return uv;
}

//------------------------------------------------------------------------------
// Compute_BarColor_Green
//------------------------------------------------------------------------------
float g_BarRatio; // ex: HP, MP, EXP 등 0.0~1.0
float g_PrevBarRatio; // 이전 프레임 비율

// 웨이브 & 색상 상수
static const float waveSpeed = 4.5; // 시간당 흐름 속도
static const float WaveFreq = 4.0; // Y축 파장 수
static const float WaveAmp = 0.02; // 진폭
float g_BarWaveAcctime; // 누적 시간

static const float3 warn1 = float3(1, 1, 0);
static const float3 warn2 = float3(1, 0.5, 0);
static const float3 warn3 = float3(1, 0, 0);
static const float warnAlpha = 0.35; // 최대 투명도 (0~1)

float4 Compute_BarColor(float2 uv)
{
    float4 tex = g_DiffuseTexture.Sample(g_LinearSampler, uv);

    // 1) 테두리·배경: 원본 유지
    bool bFill = tex.g > tex.r && tex.g > tex.b && tex.g > 0.3;


    if (!bFill)
    {
        return float4(tex.rgb, tex.a * g_AlphaValue);
    }

    // 2) 물결 오프셋
    float waveOff = sin(uv.y * WaveFreq + g_BarWaveAcctime * waveSpeed) * WaveAmp;
    float xAdj = uv.x + waveOff;

    // 3) 완전 깎인 뒤
    if (xAdj > g_PrevBarRatio)
    {
        // tex.a * g_AlphaValue: 원래 전체 알파
        // * cutAlpha: 깎인 뒤 보일 비율
        float a = tex.a * g_AlphaValue * 0.1;
        return float4(0, 0, 0, a);
    }

    // 4) 아직 남은 구간: 원본 텍스처
    if (xAdj < g_BarRatio)
        return float4(tex.rgb, tex.a * g_AlphaValue);

    // 5) 깎이는 경고 구간
    float range = g_PrevBarRatio - g_BarRatio;
    float t = saturate((xAdj - g_BarRatio) / range);

    // 색상 단계
    float3 col = (t < 0.33) ? warn1 : (t < 0.66) ? warn2 : warn3;

    // 알파 보간: 1 → warnAlpha
    float a = lerp(tex.a * g_AlphaValue, tex.a * g_AlphaValue * warnAlpha, t);

    return float4(col, a);
}

//------------------------------------------------------------------------------
// Compute_BarColor_Red
//------------------------------------------------------------------------------
static const float3 warn1_Red = float3(1, 1, 0);
static const float3 warn2_Red = float3(1, 0.5, 0);
static const float3 warn3_Red = float3(1, 0, 0);
static const float warnAlpha_Red = 0.35; // 최대 투명도 (0~1)

float4 Compute_BarColor_Red(float2 uv)
{
    // 0) 원본 텍스처 샘플
    float4 tex = g_DiffuseTexture.Sample(g_LinearSampler, uv);

    // 1) 빨간 채널이 충분한 픽셀만 물결 채움
    bool bFill = (tex.r > tex.g) && (tex.r > tex.b) && (tex.r > 0.3);
    if (!bFill)
    {
        return float4(tex.rgb, tex.a * g_AlphaValue);
    }

    // 2) 물결 오프셋
    float waveOff = sin(uv.y * WaveFreq + g_BarWaveAcctime * waveSpeed) * WaveAmp;
    float xAdj = uv.x + waveOff;

    // 3) 완전 깎인 뒤 (검정+반투명)
    if (xAdj > g_PrevBarRatio)
    {
        float a = tex.a * g_AlphaValue * 0.1;
        return float4(0, 0, 0, a);
    }

    // 4) 아직 남은 구간: 텍스처 빨간색 유지
    if (xAdj < g_BarRatio)
    {
        return float4(tex.rgb, tex.a * g_AlphaValue);
    }

    // 5) 깎이는 경고 구간 (노랑,주황,빨강)
    float range = max(g_PrevBarRatio - g_BarRatio, 1e-5);
    float t = saturate((xAdj - g_BarRatio) / range);

    float3 col = (t < 0.33) ? warn1_Red
               : (t < 0.66) ? warn2_Red
                            : warn3_Red;

    float a = lerp(tex.a * g_AlphaValue,
                   tex.a * g_AlphaValue * warnAlpha_Red,
                   t);

    return float4(col, a);
}

//------------------------------------------------------------------------------
// Compute_BarColor_Pulple
//------------------------------------------------------------------------------
static const float3 LUMA_THRESHOLD = float3(0.299, 0.587, 0.114);
static const float3 BossDepletedGray = float3(0.2, 0.2, 0.2);
static const float PurpleChThreshold = 0.15f; // R, B 최소값
static const float SatThreshold = 0.3f; // 채도 최소값
static const float BlendOffset = 0.02f;

float4 Compute_BossHpBarColor(float2 uv)
{
     // 샘플 & 투명 클립
    float4 tex = g_DiffuseTexture.Sample(g_LinearSampler, uv);
    if (tex.a < 0.01f)
        clip(-1);

    // 채널 값과 채도 계산
    float r = tex.r, gch = tex.g, b = tex.b;
    float maxRGB = max(max(r, gch), b);
    float minRGB = min(min(r, gch), b);
    float sat = (maxRGB - minRGB) / (maxRGB + 1e-5);

    //보라 그라데이션 여부 판단
    bool isGradient = (r > PurpleChThreshold)
                   && (b > PurpleChThreshold)
                   && (sat > SatThreshold);

    //x좌표 기준 (물결 로직 제외)
    float xAdj = uv.x;

    // 데미지 입은 뒤: 보라 영역만 회색, 나머지 원본 유지
    if (xAdj > g_PrevBarRatio)
    {
        if (isGradient)
            return float4(BossDepletedGray, tex.a * g_AlphaValue);
        else
            return float4(tex.rgb, tex.a * g_AlphaValue);
    }

    // 남은 체력 구간: 모두 원본
    if (xAdj < g_BarRatio)
        return float4(tex.rgb, tex.a * g_AlphaValue);

    // 중간 블렌딩 구간: BlendOffset을 더해 폭을 늘림
    float range = max((g_PrevBarRatio + BlendOffset) - g_BarRatio, 1e-5);
    float t = saturate((xAdj - g_BarRatio) / range);

    if (isGradient)
    {
        float3 col = lerp(tex.rgb, BossDepletedGray, t);
        float a = lerp(tex.a * g_AlphaValue,
                          tex.a * g_AlphaValue * 0.5f,
                          t);
        return float4(col, a);
    }
    else
    {
        return float4(tex.rgb, tex.a * g_AlphaValue);
    }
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
    float4 vProjPos : TEXCOORD1;
};

struct PS_IN
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
    float4 vProjPos : TEXCOORD1;
};

struct PS_OUT
{
    vector vColor : SV_TARGET0;
};

// 리턴값 VS_MAIN(float3 vPosition : POSITION, float2 vTexcoord : TEXCOORD0)
VS_OUT VS_MAIN(VS_IN In)
{
    // 제로 메모리를 하는것과 같다.
    VS_OUT Out = (VS_OUT)0;

    matrix matWV, matWVP;

    matWV = mul(g_WorldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

     // In.vPosition이 3Dv이기때문에 4DM과 곱할 수 없어서 vector로 형변환하고 1을 채워준 것(기존코드)
    Out.vPosition = mul(vector(In.vPosition, 1.f), matWVP);
    Out.vTexcoord = In.vTexcoord;
    Out.vProjPos = Out.vPosition;

    return Out;
}

PS_OUT PS_TextureDivision(PS_IN In)
{

    PS_OUT Out = (PS_OUT) 0;

    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);

    if (col.a <= 0.01f)
        clip(-1.0f);

    col.a *= g_AlphaValue;
    Out.vColor = col;
    return Out;
}

PS_OUT PS_Exp(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;


    // 1) 타일 & UV 계산 (uv 는 [tileOffset, tileOffset+1/div] 범위)
    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);
    if (col.a <= 0.01f)
        clip(-1);

    // 2) 타일 내부 로컬 UV (0..1)
    float2 localUV = frac(uv * g_Texture_Division);

    // 3) 중심으로부터 벡터 계산
    float2 dir = localUV - 0.5f;

    // 4) -PI..PI 각도
    float angle = atan2(dir.y, dir.x);

    // 5) 0..1 정규화 (0 = +X, CCW 양수)
    const float TWO_PI = 6.28318530718f;
    float norm = angle / TWO_PI + 0.5f;

    // 6) 시작점을 5시 방향으로 이동
    static const float SHIFT = 0.37f; //666667
    float progress = frac(norm + SHIFT);

    // 7) 진행도보다 크면 버림
    if (progress > g_ExpRatio)
        clip(-1);

    // 8) 알파 처리
    col.a *= g_AlphaValue;
    Out.vColor = col;
    return Out;
}

PS_OUT PS_InvenWieght(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;


    // 1) 타일 & UV 계산 (uv 는 [tileOffset, tileOffset+1/div] 범위)
    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);
    if (col.a <= 0.01f)
        clip(-1);

    // 2) 타일 내부 로컬 UV (0..1)
    float2 localUV = frac(uv * g_Texture_Division);

    // 3) 중심으로부터 벡터 계산
    float2 dir = localUV - 0.5f;

    // 4) -PI..PI 각도
    float angle = atan2(dir.y, dir.x);

    // 5) 0..1 정규화 (0 = +X, CCW 양수)
    const float TWO_PI = 6.28318530718f;
    float norm = angle / TWO_PI + 0.5f;

    // 6) 시작점을 5시 방향으로 이동
    static const float SHIFT = 0.25f;
    float progress = frac(norm + SHIFT);

    // 7) 진행도보다 크면 버림
    if (progress > g_ExpRatio)
        clip(-1);

    // 8) 알파 처리
    col.a *= g_AlphaValue;
    Out.vColor = col;
    return Out;
}

PS_OUT PS_TextureDivision_Loop(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    // 기본 UV 계산
    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);

    // 투명도 클리핑
    if (col.a <= 0.01f)
        clip(-1.0f);

    // 알파 적용
    col.a *= g_AlphaValue;

    // 클릭 상태면 원본 색과 흰색을 보간
    if (g_bClicked)
    {
        // 0~1 사이를 반복하는 삼각파 형태
        float t = abs(sin(g_ClickTime * 3.14159 * 2.0 * g_BlinkSpeed));
        col.rgb = lerp(col.rgb, float3(1.0, 1.0, 1.0), t);
    }

    Out.vColor = col;
    return Out;
}

PS_OUT PS_TextureDivision_Glow(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);

    if (col.a <= 0.01f)
        clip(-1.0f);

    float breath = GetBreathFactor();
    float luminance = GetLuminanceGlow(col.rgb);
    col.rgb += luminance * 0.15f;
    col.rgb *= breath;
    col.a *= g_AlphaValue * breath;

    Out.vColor = col;
    return Out;
}

PS_OUT PS_TextureDivision_Glow_For_Black(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    // 1. UV 분할 처리
    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);

    // 2. 밝기 기반으로 배경 제거
    float luminance = GetLuminanceGlow(col.rgb);
    if (luminance < 0.03f)
        clip(-1.0f); // 배경 제거

    // 3. 숨쉬기 + 글로우 적용
    float breath = GetBreathFactor();
    float3 glowColor = col.rgb + luminance * 0.2f;

    Out.vColor.rgb = glowColor * breath;
    Out.vColor.a = saturate(luminance * g_AlphaValue * breath);

    return Out;
}


PS_OUT PS_Fade_In(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    // 타일 위치 계산
    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    // UV 변환 적용
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);
    // 원래 텍스처 색상 샘플링
    float4 sampled = g_DiffuseTexture.Sample(g_LinearSampler, uv);

    // 알파값 적용
    float breath = GetBreathFactor();
    sampled.rgb *= breath;
    sampled.a *= g_AlphaValue * breath;

    // g_Color_Value 기반으로 색상 변경 (1이면 흰색, 0이면 원래 텍스처)
    sampled.rgb = lerp(sampled.rgb, float3(1.0, 1.0, 1.0), g_Color_Value);
    Out.vColor = sampled;

    return Out;
}

float4 PS_Video_NV12(PS_IN In) : SV_Target
{
    float2 uv = In.vTexcoord;

    // 1) 화면 50px을 정규화된 UV로 변환
    float dy = 20.0 / 1080.0;
    float2 uvY = uv;
    float2 uvUV = uv + float2(0, dy);

    // 2) 범위 밖 UV는 클램프
    uvY = saturate(uvY);
    uvUV = saturate(uvUV);

    // 3) Y/U/V 샘플링
    float Y = g_YTexture.Sample(g_PointSampler_BORDER, uvY).r;
    float2 UV = g_UVTexture.Sample(g_PointSampler_BORDER, uvUV).rg - 0.5;
    float U = UV.x;
    float V = UV.y;

    // 4) BT.601 YUV→RGB
    float3 rgb;
    rgb.r = Y + 1.402 * V;
    rgb.g = Y - 0.344136 * U - 0.714136 * V;
    rgb.b = Y + 1.772 * U;

    // 5) 그린만 남은 픽셀 감지 (Threshold는 상황에 맞게 조절)
    const float eps = 0.01;
    if (rgb.r < eps && rgb.b < eps && rgb.g >= eps)
    {
        // 전부 블랙
        return float4(0, 0, 0, g_FadeAlpha);
    }

    // 6) 정상 픽셀: 페이드 적용
    float4 color = float4(rgb, 1.0);
    color.rgb *= g_FadeAlpha;
    color.a = g_FadeAlpha;
    return color;
}

float4 PS_Video_NV12_Title(PS_IN In) : SV_Target
{
    float2 uv = In.vTexcoord;

    // 1) 화면 50px을 정규화된 UV로 변환
    float dy = 15.0 / 1080.0;
    float2 uvY = uv;
    float2 uvUV = uv +float2(0, dy);

    // 2) 범위 밖 UV는 클램프
    uvY = saturate(uvY);
    uvUV = saturate(uvUV);

    // 3) Y/U/V 샘플링
    float Y = g_YTexture.Sample(g_PointSampler_BORDER, uvY).r;
    float2 UV = g_UVTexture.Sample(g_PointSampler_BORDER, uvUV).rg - 0.5;
    float U = UV.x;
    float V = UV.y;

    // 4) BT.601 YUV→RGB
    float3 rgb;
    rgb.r = Y + 1.402 * V;
    rgb.g = Y - 0.344136 * U - 0.714136 * V;
    rgb.b = Y + 1.772 * U;

    // 5) 그린만 남은 픽셀 감지 (Threshold는 상황에 맞게 조절)
    const float eps = 0.01;
    if (rgb.r < eps && rgb.b < eps && rgb.g >= eps)
    {
        // 전부 블랙
        return float4(0, 0, 0, g_FadeAlpha);
    }

    // 6) 정상 픽셀: 페이드 적용
    float4 color = float4(rgb, 1.0);
    color.rgb *= g_FadeAlpha;
    color.a = g_FadeAlpha;
    return color;
}


// 트랜지션 효과 1 (흰 → 검)
PS_OUT PS_Transition_Black(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    // 트랜지션 마스크 샘플링 (g_DiffuseTexture 사용)
    float Sample = g_DiffuseTexture.Sample(g_MaskSampler, In.vTexcoord).r;
    // 반전 적용하여 검정부터 사라지고 흰색이 마지막에 사라지도록 변경
    float fAlpha = saturate(((1.0 - Sample) - g_AlphaValue) * 5.0f);

    float breath = GetBreathFactor();
    fAlpha *= breath;

    // 최종 출력 색상 (흑백 마스크를 투명도로 활용)
    Out.vColor = float4(0, 0, 0, fAlpha); // 흰색이 마지막에 사라짐

    return Out;
}

// 트랜지션 효과 2
PS_OUT PS_Transition_White(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    // 마스크 텍스처 사용 (g_DiffuseTexture)
    float Sample = g_DiffuseTexture.Sample(g_MaskSampler, In.vTexcoord).r;

    // 마스크 값보다 g_AlphaValue가 크면 픽셀 표시 (부드럽게)
    float fAlpha = saturate((Sample - g_AlphaValue) * 4.0f);

    float breath = GetBreathFactor();
    fAlpha *= breath;

    // 출력 색상 - 검정 배경 + 점점 사라지는 형태
    Out.vColor = float4(0.0f, 0.0f, 0.0f, fAlpha);

    return Out;
}

PS_OUT PS_Transition_DualPhase(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 uv = In.vTexcoord;
    float alpha = g_AlphaValue; // 0.0~1.0

    // 마스크 텍스처 (흰색 = 빨리 벗겨짐)
    float maskValue = g_DiffuseTexture.Sample(g_MaskSampler, uv).r;

    // 마스크 값이 알파보다 크면 → 그 픽셀은 검정이 벗겨짐
    float fadeOut = smoothstep(maskValue - 0.1f, maskValue + 0.1f, alpha);

    // 숨쉬기 효과 반영
    float breath = GetBreathFactor();

    //  "처음엔 검정 → 점점 사라짐"
    float finalAlpha = (1.0f - fadeOut) * breath;

    // 출력: 검정 알파 마스크
    Out.vColor = float4(0.f, 0.f, 0.f, finalAlpha);
    return Out;
}


PS_OUT PS_AnimatedBar(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;
    Out.vColor = Compute_BarColor(In.vTexcoord);
    return Out;
}

PS_OUT PS_StaticBar(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;
    // 숨쉬기 무시를 원하면 GetBreathFactor() 대신 1.0f를 고정
    Out.vColor = Compute_BarColor(In.vTexcoord);
    return Out;
}

PS_OUT PS_StaticBar_Red(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;
    // 숨쉬기 무시를 원하면 GetBreathFactor() 대신 1.0f를 고정
    Out.vColor = Compute_BarColor_Red(In.vTexcoord);

    return Out;
}

PS_OUT PS_TextureDivision_Glow_HueSaturation_Special(PS_IN In)
{
    /*
    이 셰이더는 흑백/흰색 기반 텍스처에 "빛나는 색"을 자연스럽게 입히는 역할을 한다.
    - 어두운 부분(문양 내부)은 거의 색이 변하지 않고
    - 중간 밝기(문양 테두리)는 부드럽게 색이 덮여
    - 밝은 부분(외곽/빛)은 완전히 타겟 색으로 흡수된다
    */

    PS_OUT Out = (PS_OUT) 0;

    // 1. 현재 사용할 텍스처 영역 계산 (분할 텍스처 사용 시)
    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);

    // 2. 해당 픽셀의 색상을 샘플링
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);

    // 3. 완전히 투명한 픽셀은 렌더링하지 않음
    if (col.a < 0.01f)
        clip(-1.0f);

    // 4. 타겟 색상 정의 (예: 붉은색/푸른색 계열로 숨쉬는 듯한 빛 효과)
    float breath = GetBreathFactor(); // 시간에 따라 0~1로 변화
    float3 targetColor = g_HueSaturation.rgb * breath;

    // 5. 현재 픽셀의 밝기 계산 (0 = 완전 검정, 1 = 완전 흰색)
    float luminance = GetLuminanceGlow(col.rgb);

    /*
    6. 밝기에 따라 얼마나 targetColor로 보간할지를 결정
       → 예시: 선 그림자(luminance=0.1)는 거의 그대로, 회색 테두리(0.4)는 절반 보간, 흰색(0.9)은 완전 보간
       → (luminance - 0.13) * 5.0 : 밝기 기준을 0.13부터 시작해서 넓게 보간
       → pow(..., 2.4) : 너무 급격한 변화 방지
    */
    float tintPower = pow(saturate((luminance - 0.13f) * 5.0f), 2.4f);

    // 7. 위에서 계산한 tintPower만큼 현재 색상을 타겟 색상과 보간
    float3 finalColor = lerp(col.rgb, targetColor, tintPower);

    /*
    8. 밝기가 0.14 ~ 0.82인 경우 (문양 테두리, 외곽선 등)
       → 추가적으로 한 번 더 보간해서 떨림 현상 줄이기
       → 이 범위는 선명한 디테일이 많이 존재하는 영역이라 보간을 부드럽게 도와줌
    */
    if (luminance > 0.14f && luminance < 0.82f)
        finalColor = lerp(finalColor, targetColor, 0.55f);

    // 9. 최종 알파값 적용 (전체 투명도 조절 가능)
    float finalAlpha = col.a * g_AlphaValue;

    // 10. 결과 색상 출력
    Out.vColor = float4(finalColor, finalAlpha);
    return Out;
}

// RGB → HSV
float3 RGBtoHSV(float3 c)
{
    float4 K = float4(0.0, -1.0 / 3.0, 2.0 / 3.0, -1.0);
    float4 p = lerp(float4(c.bg, K.wz), float4(c.gb, K.xy), step(c.b, c.g));
    float4 q = lerp(float4(p.xyw, c.r), float4(c.r, p.yzx), step(p.x, c.r));
    float d = q.x - min(q.w, q.y);
    float e = 1.0e-10;
    return float3(abs((q.w - q.y) / (6.0 * d + e)), d / (q.x + e), q.x);
}

// HSV → RGB
float3 HSVtoRGB(float3 c)
{
    float4 K = float4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
    float3 p = abs(frac(c.xxx + K.xyz) * 6.0 - K.www);
    return c.z * lerp(K.xxx, saturate(p - K.xxx), c.y);
}

// Hue 정확히 회전 (0~1 내에서 shift)
float3 ShiftHue_Accurate(float3 rgb, float shift)
{
    float3 hsv = RGBtoHSV(rgb);
    hsv.x = frac(hsv.x + shift); // Hue 회전
    return HSVtoRGB(hsv);
}
PS_OUT PS_TextureDivision_Glow_HueSaturation_FullTint(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    // 타일 처리
    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);

    // 텍스처 샘플링
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);
    if (col.a < 0.01f)
        clip(-1.0f);

    // 숨쉬기 효과
    float breath = GetBreathFactor();

    // 좌 → 우 흐름값
    float gradRatio = saturate(In.vTexcoord.x);

    // 좌측: 선택한 색 (살짝 밝게)
    float3 selectedColor = g_HueSaturation.rgb * 1.1;

    // 우측: 다음 계열 색상 (Hue 기준 자연 이동)
    float3 alteredColor = ShiftHue_Accurate(g_HueSaturation.rgb, 0.07f);

    // 그라데이션 색 보간
    float3 gradColor = lerp(selectedColor, alteredColor, gradRatio) * breath;

    // 최종 알파 및 출력
    float finalAlpha = col.a * g_AlphaValue;
    Out.vColor = float4(gradColor, finalAlpha);
    return Out;
}

PS_OUT PS_TextureDivision_GradientBlend(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);

    if (col.a <= 0.01f)
        clip(-1.0f);

    // 숨쉬기 계수
    float breath = GetBreathFactor();

    // UV.y 기준 상단 → 하단 색상 보간
    float ratio = saturate(1.0 - In.vTexcoord.y);
    float3 blended = lerp(g_BottomColor.rgb, g_TopColor.rgb, ratio);

    // 최종 색상에 곱셈 (乘)
    col.rgb *= blended;
    col.a *= g_AlphaValue * breath;

    Out.vColor = col;
    return Out;
}

// new pixel shader that masks diffuse by mask texture:
PS_OUT PS_TextureDivision_Masked(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    // 1) diffuse UV 계산
    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);

    // 2) 마스크 샘플링 (올바른 채널 & UV)
    float maskVal = g_MaskTexture.Sample(g_LinearSampler, uv).a;
    clip(maskVal - 0.01f);

    // 3) diffuse 샘플링 & 마스크 적용
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);
    col.rgb *= maskVal;
    col.a *= maskVal * g_AlphaValue;

    Out.vColor = col;
    return Out;
}

PS_OUT PS_TextureDivision_Reveal_MovingMask(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    // 1) Diffuse atlas UV
    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);

    // 2) 원본 → 그레이
    float4 orig = g_DiffuseTexture.Sample(g_LinearSampler, uv);
    float lum = dot(orig.rgb, float3(0.3, 0.59, 0.11));
    float3 gray = lum.xxx;

    // 3) 현재 셀(raw) 알파 (스크롤 & 애니 Offset)
    float2 mTile = Get_TextureXY(g_Mask_CurUvIndex, g_Mask_Division);
    float2 mUV = Get_MaskUV(In.vTexcoord, mTile, g_Mask_Division);
    mUV.y = frac(mUV.y + g_MaskOffset.y);
    float rawA = g_MaskTexture.Sample(g_MaskSampler, mUV).a * g_MaskIntensity;

    // 4) 전체 시트에서 이 픽셀 행 위치 계산
    float globalY = mTile.y + (1.0f - In.vTexcoord.y);

    // 5) 전기 회로가 올라간 만큼(globalY ≤ progress)만 칠하기
    float passedA = step(globalY, g_MaskScrollProgress);

    // 6) 스크롤된 부분 먼저 컬러로 (디퓨즈 컬러)
    float3 colorAfterScroll = lerp(gray, orig.rgb, passedA);

    // 7) 전기회로 부분은 순수 화이트로 오버레이
    float3 finalRGB = lerp(colorAfterScroll, float3(1, 1, 1), rawA);

    Out.vColor = float4(finalRGB, orig.a * g_AlphaValue);
    return Out;
}


PS_OUT PS_TextureDivision_GlowSimple(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    // 1) UV 분할 처리
    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);

    // 2) 텍스처 샘플링
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);
    if (col.a <= 0.01f)
        clip(-1);

    // 3) 루미넌스 계산
    float lum = GetLuminanceGlow(col.rgb);

    // 4) Threshold 이상의 밝은 부분에만 글로우 적용
    const float glowThreshold = 0.5f; // 이 값 이상인 루미넌스만
    const float glowStrength = 1.5f; // 얼마나 강하게 퍼질지
    float glowFactor = saturate((lum - glowThreshold) / (1 - glowThreshold));

    // 5) 컬러 보강: 원본 + 루미넌스 기반 흰색 블룸
    float3 glowColor = lerp(col.rgb, float3(1, 1, 1), glowFactor) * glowStrength;

    // 6) 최종 컬러 & 알파
    col.rgb = lerp(col.rgb, glowColor, glowFactor);
    col.a *= g_AlphaValue;

    Out.vColor = col;
    return Out;
}

PS_OUT PS_TextureDivision_GlowLow(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    // 1) UV 분할 처리
    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);

    // 2) 텍스처 샘플링
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);
    if (col.a <= 0.01f)
        clip(-1);

    // 3) 루미넌스 계산
    float lum = GetLuminanceGlow(col.rgb);

    // 4) 기준치 확장: 더 많은 밝은 회색·흰색 계열 포함
    const float lowThreshold = 0.02f;  // 0.2 이상부터 부드럽게 보간 시작
    const float highThreshold = 0.8f; // 0.8 이상은 완전 전환
    const float glowStrength = 1.3f;

    // 5) 채도 기반 화이트 팩터
    float maxc = max(col.r, max(col.g, col.b));
    float minc = min(col.r, min(col.g, col.b));
    float saturation = (maxc > 0) ? (maxc - minc) / maxc : 0;
    float whiteFactor = 1.0f - saturation;

    // 6) 보간값 계산 및 화이트 마스크 곱하기
    float glowFactor = saturate((lum - lowThreshold) / (highThreshold - lowThreshold));
    glowFactor = pow(glowFactor, 1.5f) * whiteFactor;

    // 7) 등급 컬러 준비
    float3 glowTint = g_HueSaturation * glowStrength;

    col.rgb *= glowTint;

    // 9) 알파 적용
    col.a *= g_AlphaValue;

    Out.vColor = col;
    return Out;
}

PS_OUT PS_BreakWave(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;
    float2 uv = In.vTexcoord;

    // 1) 마스크 외곽 버림
    if (g_MaskTexture.Sample(g_MaskSampler, uv).a < 0.5f)
        discard;

    // 2) shape-relative X 계산
    float regionW = g_MaskMaxX - g_MaskMinX;
    float localX = (uv.x - g_MaskMinX) / regionW;
    if (localX < 0 || localX > g_BreakRatio)
        discard;

    // 3) 연속 타일링 UV
    float2 waveUV = float2(localX + g_WaveOffset, uv.y);

    // 4) Alpha 채널 사용 & 부드러운 임계
    float waveA = g_WaveTexture.Sample(g_LinearSampler, waveUV).a;
    // 흔한 0.5 대신 0.1~0.9 사이를 smoothstep 으로 걸면 계단 현상 완화
    float mask = smoothstep(0.1f, 0.9f, waveA);
    if (mask < 0.01f)
        discard;

    // 5) 출력
    Out.vColor = float4(1, 1, 1, mask * g_AlphaValue);
    return Out;
}

PS_OUT PS_AgeWave(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;
    float2 uv = In.vTexcoord;

    // 1) 마스크 샘플링
    float4 maskSample = g_MaskTexture.Sample(g_MaskSampler, uv);
    float maskA = maskSample.a * g_AlphaValue;
    if (maskSample.a < 0.05f)
        discard;

    // 2) shape-relative Y
    float regionH = g_MaskMaxY - g_MaskMinY;
    float localY = (uv.y - g_MaskMinY) / regionH;
    if (localY < 0 || localY > 1)
        discard;

    float threshold = 1.0f - g_AgeRatio;

    // 3) 아직 채워지지 않은 영역: 마스크만
    if (localY < threshold)
    {
        Out.vColor = float4(maskSample.rgb, maskA);
        return Out;
    }

    // 4) 채워진 영역: 웨이브 샘플링
    float waveV = saturate((localY - threshold) + g_WaveOffset);
    float2 waveUV = float2(uv.x, waveV);
    float4 waveSample = g_WaveTexture.Sample(g_LinearSampler, waveUV);
    float waveA = waveSample.a * g_AlphaValue;

    if (waveA < 0.001f)
        // 웨이브 알파 거의 0이면 마스크만
        Out.vColor = float4(maskSample.rgb, maskA);
    else
    {
        // 5) 웨이브 알파로 마스크 위에 블렌딩
        float3 color = lerp(maskSample.rgb, waveSample.rgb, waveA);
        // 알파는 마스크 알파 + (1-maskA)*waveA 로 합성
        float a = maskA + (1.0f - maskA) * waveA;
        Out.vColor = float4(color, a);
    }

    return Out;
}


PS_OUT PS_BossHpBar(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;
    Out.vColor = Compute_BossHpBarColor(In.vTexcoord);
    return Out;
}


PS_OUT PS_DYE(PS_IN In)
{
 // g_AlphaValue는 유아이측에서 페이드인 페이드 아웃으로 사용하는 알파 값입니다.
    // tile과 uv는 타일링된 스프라이트 이미지에서 해당 아이콘을 선택하기 위한 식입니다.

    // 장비의 파츠별 색상을 정해 줄 컬러값은 전역변수로 두었고, CItemImg클래스에서 바인딩 해두었어요.
    //float4 g_DYE_ColorPart_0 = float4(1, 0, 0, 1); // 테스트용 코드로 쓴 것
    //float4 g_DYE_ColorPart_1 = float4(0, 1, 0, 1);
    //float4 g_DYE_ColorPart_2 = float4(0, 0, 1, 1);
    //float4 g_DYE_ColorPart_3 = float4(0.8f.xxx, 1);

    // 결론적으로 아래의 코드는 디퓨즈 자체를 출력할때의 내용입니다.
    PS_OUT Out = (PS_OUT) 0;

    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);

    if (col.a <= 0.01f)
        clip(-1.0f);

    // 현재 컬러는 r,g,b 중 어떤 값이 차지할지 결정한다.
    // - 애매하게 컬러가 (0.16f, 0.03f, 0) 처럼 값이 약간씩 붙어있는게 있는데, 우리는 진짜 식은 모르니까 색 하나만으로 결정하자.
    // - if 문 안쓰려고 열심히 했는데, 하하 못하겠네
    float4 color = 0;
    if (step(col.r + col.g + col.b, 0.01f)) // r,g,b를 합친 값이 너무 작다면 [3] 번째 컬러
        color = g_DYE_ColorPart_3;
    else if (step(col.g, col.r) && step(col.b, col.r))
        color = g_DYE_ColorPart_0 * col.r * 5.0f; // r이 가장 크다면 [0]
    else if (step(col.b, col.g))
        color = g_DYE_ColorPart_1 * col.g * 5.0f; // g가 더 크다면 [1]
    else
        color = g_DYE_ColorPart_2 * col.b * 5.0f; // else로 b가 더 크다면 [2]


    col.a *= g_AlphaValue;
    col.xyz = color.xyz;
    Out.vColor = col;
    return Out;
}

// CustomDYEUI_Pass
PS_OUT PS_CustomDYE(PS_IN In)
{
    // g_AlphaValue는 유아이측에서 페이드인 페이드 아웃으로 사용하는 알파 값입니다.
    // tile과 uv는 타일링된 스프라이트 이미지에서 해당 아이콘을 선택하기 위한 식입니다.

    // 장비의 파츠별 색상을 정해 줄 컬러값은 전역변수로 두었고, CItemImg클래스에서 바인딩 해두었어요.
    //float4 g_DYE_ColorPart_0 = float4(1, 0, 0, 1); // 테스트용 코드로 쓴 것
    //float4 g_DYE_ColorPart_1 = float4(0, 1, 0, 1);
    //float4 g_DYE_ColorPart_2 = float4(0, 0, 1, 1);
    //float4 g_DYE_ColorPart_3 = float4(0.8f.xxx, 1);

    // 결론적으로 아래의 코드는 디퓨즈 자체를 출력할때의 내용입니다.
    PS_OUT Out = (PS_OUT) 0;

    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);

    if (col.a <= 0.01f)
        clip(-1.0f);

    // 현재 컬러는 r,g,b 중 어떤 값이 차지할지 결정한다.
    // - 애매하게 컬러가 (0.16f, 0.03f, 0) 처럼 값이 약간씩 붙어있는게 있는데, 우리는 진짜 식은 모르니까 색 하나만으로 결정하자.
    // - if 문 안쓰려고 열심히 했는데, 하하 못하겠네
    float4 color = 0;
    if (step(col.r + col.g + col.b, 0.01f)) // r,g,b를 합친 값이 너무 작다면 [3] 번째 컬러
        color = g_DYE_ColorPart_3;
    else if (step(col.g, col.r) && step(col.b, col.r))
        color = g_DYE_ColorPart_0 * col.r * 5.0f; // r이 가장 크다면 [0]
    else if (step(col.b, col.g))
        color = g_DYE_ColorPart_1 * col.g * 5.0f; // g가 더 크다면 [1]
    else
        color = g_DYE_ColorPart_2 * col.b * 5.0f; // else로 b가 더 크다면 [2]


    col.a *= g_AlphaValue;
    col.xyz = color.xyz;
    Out.vColor = col;
    return Out;
}

PS_OUT PS_MaskByDivision(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 tile = Get_TextureXY(g_Texture_Index, g_Texture_Division);
    float2 uv = Get_TextureUV(In.vTexcoord, tile, g_Texture_Division);
    float4 col = g_DiffuseTexture.Sample(g_LinearSampler, uv);

    if (col.a <= 0.01f)
        clip(-1.0f);

    float2 texel = g_FaceExtent / g_FaceViewport;
    float2 faceUV = g_FaceNormalizedCenter + (In.vTexcoord - float2(0.5f, 0.5f)) * texel;
    float4 face = g_FaceTexture.Sample(g_LinearSampler, faceUV);

    col.a *= g_AlphaValue;
    Out.vColor = float4(face.xyz, col.a);
    return Out;
}

PS_OUT PS_MiniMap(PS_IN In)
{
    float2 uv = In.vTexcoord;

    // 1) 마스크
    float4 mask = g_MaskTexture.Sample(g_MaskSampler, uv);
    if (mask.a < 0.01f)
        discard;

    // 2) 확대(zoom) + 패닝(pan)
    float2 centered = uv - 0.5; // –0.5~+0.5
    float2 zoomed = centered / g_MiniMapScale + g_MiniMapOffset;
    float2 mapUV = saturate(zoomed);

    // 3) 미니맵 샘플
    float4 mapC = g_WaveTexture.Sample(g_LinearSampler, mapUV);

    // 4) 출력 (RGB from map, A from mask×전체알파)
    PS_OUT Out;
    Out.vColor.rgb = mapC.rgb;
    Out.vColor.a = mask.a * g_AlphaValue;
    return Out;
}

technique11 DefaultTechnique
{
    // 기본 UV나눔          0
    pass Division_2D_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1.f, 1.f, 1.f, 1.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_TextureDivision();
    }

    // UV나눔 +글로우        1
    pass Division_2D_Pass_Glow
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1.f, 1.f, 1.f, 1.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_TextureDivision_Glow();
    }

    // UV나눔 +글로우 + 배경이 블랙인 Texture 경우       2
    pass Division_2D_Pass_Glow_For_Black
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1.f, 1.f, 1.f, 1.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_TextureDivision_Glow_For_Black();
    }

    // UV 나눔 + 색상 보정        3
    pass Division_2D_Change_Color_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1.f, 1.f, 1.f, 1.f), 0xffffffff);


        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Fade_In();
    }

    // 4
    pass Transition_Black_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1.f, 1.f, 1.f, 1.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Transition_Black();
    }
    // 5
    pass Transition_White_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1.f, 1.f, 1.f, 1.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Transition_White();
    }

    // 덮기 → 사라짐 2단계 전이      6
    pass Transition_DualPhase_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1.f, 1.f, 1.f, 1.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Transition_DualPhase();
    }

    // 숨쉬는 효과 있는 바      7
    pass Bar_Animated_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1.f, 1.f, 1.f, 1.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_AnimatedBar();
    }

    // 숨쉬는 효과 없는 바      8
    pass Bar_Static_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1.f, 1.f, 1.f, 1.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_StaticBar();
    }

    // UV나눔 +글로우 + 틴트 컬러 적용     9
    pass Division_2D_Pass_Glow_Huesaturation_Special
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1.f, 1.f, 1.f, 1.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_TextureDivision_Glow_HueSaturation_Special();
    }

// UV나눔 +글로우 + 틴트 컬러 적용     10
    pass Division_2D_Pass_Glow_HueSaturation_FullTint
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1.f, 1.f, 1.f, 1.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_TextureDivision_Glow_HueSaturation_FullTint();
    }

// 11
    pass Division_2D_Pass_GradientBlend
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1.f, 1.f, 1.f, 1.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_TextureDivision_GradientBlend();
    }

// 12
    pass Bar_Wave_Red_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_StaticBar_Red();
    }

// 13
    pass Mask_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_TextureDivision_Reveal_MovingMask();
    }

// 14
    pass DifaultGlow_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_TextureDivision_GlowSimple();
    }

    // 15
    pass BreakGaugePass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_BreakWave();
    }

// 16
    pass BossHpBar_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_BossHpBar();
    }

// 17
    pass LowGlow_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_TextureDivision_GlowLow();
    }

// 18
    pass DYE_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_DYE();
    }

// 19
    pass TextureDivision_Loop_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_TextureDivision_Loop();
    }

// 20
    pass CustomDYE_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_CustomDYE();
    }

// 21
    pass AgePass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_AgeWave();
    }

// 22
    pass ExpPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Exp();
    }

// 23
    pass FacePass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MaskByDivision();
    }

// 24
    pass MiniMapPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MiniMap();
    }

//25
    pass Video_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Video_NV12();
    }

//26
    pass TitleVideo_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Video_NV12_Title();
    }

//27
    pass InvenWieght_Pass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_AlphaBlend, float4(1, 1, 1, 1), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_InvenWieght();
    }

}
