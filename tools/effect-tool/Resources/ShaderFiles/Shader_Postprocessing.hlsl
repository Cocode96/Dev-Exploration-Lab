#include "Engine_Shader_Defines.hlsli"

matrix g_ViewMatrix;
matrix g_ProjMatrix;
matrix g_ProjMatrixInv;

float2 g_ViewportSize;
float2 g_BlurStrength;  // x = inner, y = outer
float2 g_BlurRadius;    // x = inner, y = outer

Texture2D g_BackBufferTexture;
Texture2D g_CompositedTexture;
Texture2D g_MonoTexture;
Texture2D g_DepthMap;

Texture2D g_DistortionMaskTexture;

float g_CompositedStrength;
float g_BloomThreshold;
float g_StartPoint;
float g_DestPoint;
float g_Strength;
float4 g_Color;

float g_fDistortionPower;
float g_fFalloffStart;
float g_fFalloffEnd;
float g_fTime;
float g_fStartTime;

float2 g_vSlashDir; // 슬래시 방향 (normalized)
float g_fSlashCenter; // 기본 중심 위치 (ex: 0.0)
float g_fSlashWidth; // 베임 범위

// 화면의 후처리용 VIBuffer_Rect는 -0.5 ~ 0.5 좌표
// -> *2 하여 -1 ~ 1로 맞춰주고있음

static const float g_GaussianWeights[4] =
{
    0.3989, // 중심 (i = 0)
    0.2419, // |i| = 1
    0.0539, // |i| = 2
    0.0044 // |i| = 3
};

static float3 g_vRandom[16] =
{
    float3(0.2024537f, 0.841204f, -0.9060141f),
    float3(-0.2200423f, 0.622339f, -0.6275431f),
    float3(0.3677695f, 0.108645f, -0.4465777f),
    float3(0.8775565f, 0.461754f, -0.6427765f),
    float3(0.7867433f, -0.141479f, -0.1567957f),
    float3(-0.843965f, -0.825186f, -0.1956551f),
    float3(0.401554f, -0.422408f, -0.3600181f),
    float3(-0.7995027f, -0.808455f, 0.0726541f),
    float3(-0.7579573f, -0.5583051f, 0.2347527f),
    float3(-0.0453853f, -0.2563961f, 0.592745f),
    float3(0.4935313f, -0.252794f, -0.6348547f),
    float3(0.0780652f, 0.145211f, 0.2202827f),
    float3(-0.403771f, -0.9263877f, 0.4691821f),
    float3(0.7412991f, 0.6029875f, 0.6342437f),
    float3(-0.6557934f, 0.2834622f, 0.318863f),
    float3(-0.0001783f, 0.2834622f, 0.8349329f),
};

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

VS_OUT VS_MAIN(VS_IN In)
{
    VS_OUT Out = (VS_OUT) 0;
    Out.vPosition = vector(In.vPosition * 2.f, 1.f);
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

// 공통 블러 세기 계산 함수
float GetBlurStrength(float dist, float innerRadius, float outerRadius, float innerStrength, float outerStrength)
{
    float t = (dist - innerRadius) / max(outerRadius - innerRadius, 0.0001f);
    t = saturate(t); // clamp(0, 1)

    float isInner = step(dist, innerRadius); // 1 if dist <= inner
    float isOuter = step(outerRadius, dist); // 1 if dist >= outer
    float isMiddle = 1.0f - isInner - isOuter; // 1 if inner < dist < outer

    return
        isInner * innerStrength +
        isMiddle * lerp(innerStrength, outerStrength, t) +
        isOuter * outerStrength;
}

PS_OUT PS_MAIN_BLUR_X(PS_IN In)
{
    PS_OUT Out;

    float2 uv = In.vTexcoord;
    float2 center = float2(0.5f, 0.5f);
    float2 offset = uv - center;

    // 타원 보정 (X 방향만)
    offset.x *= g_ViewportSize.x / g_ViewportSize.y;

    float dist = length(offset);
    float blurStrength = GetBlurStrength(dist, g_BlurRadius.x, g_BlurRadius.y, g_BlurStrength.x, g_BlurStrength.y);
    float4 color = 0;
    int taps = 3;

    for (int i = -taps; i <= taps; ++i)
    {
        float2 sampleOffset = float2(i * blurStrength, 0) / g_ViewportSize;
        float weight = g_GaussianWeights[abs(i)];
        color += g_BackBufferTexture.Sample(g_LinearClampSampler, uv + sampleOffset) * weight;
    }

    Out.vColor = color;
    return Out;
}

PS_OUT PS_MAIN_BLUR_Y(PS_IN In)
{
    PS_OUT Out;

    float2 uv = In.vTexcoord;
    float2 center = float2(0.5f, 0.5f);
    float2 offset = uv - center;

    offset.x *= g_ViewportSize.x / g_ViewportSize.y;
    float dist = length(offset);
    float blurStrength = GetBlurStrength(dist, g_BlurRadius.x, g_BlurRadius.y, g_BlurStrength.x, g_BlurStrength.y);

    float4 color = 0;
    int taps = 3;

    for (int i = -taps; i <= taps; ++i)
    {
        float2 sampleOffset = float2(0, i * blurStrength) / g_ViewportSize;
        float weight = g_GaussianWeights[abs(i)];
        color += g_BackBufferTexture.Sample(g_LinearClampSampler, uv + sampleOffset) * weight;
    }

    Out.vColor = color;

    // for debug. inner 구간과 outer 구간. 그리고 보간되는 구간을 확인하고 싶을 때 체크
    //float isInner = step(dist, g_BlurRadius.x); // 1 if dist <= inner
    //float isOuter = step(g_BlurRadius.y, dist); // 1 if dist >= outer
    //float isMiddle = 1.0f - isInner - isOuter; // 1 if inner < dist < outer
    //Out.vColor = float4(isInner, isOuter, isMiddle, 1);

    return Out;
}

PS_OUT PS_MAIN_BRIGHTPASS(PS_IN In)
{
    PS_OUT Out;

    float3 color = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord).rgb;
    float3 emissiveMask = g_CompositedTexture.Sample(g_LinearClampSampler, In.vTexcoord).rgb;
    //float brightness = dot(color, float3(0.2126, 0.7152, 0.0722));

    //float resThreshold = step(g_BloomThreshold, brightness); // 바닥에 하얀 점이 하나씩 있는게 빛나서 제외
    float resThreshold = 0.0f;
    float resEmissive = step(0.001f, emissiveMask.x);

    float mask = saturate(resThreshold + resEmissive);
    float3 result = mask * color;
    Out.vColor = float4(result, mask);
    return Out;
}

PS_OUT PS_MAIN_COMPOSITE(PS_IN In)
{
    PS_OUT Out;

    float4 scene = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    float4 bloom = g_CompositedTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    //float3 finalColor = lerp(scene.xyz, bloom.xyz, bloom.a);
    float3 finalColor = scene.xyz + bloom.xyz * g_CompositedStrength * bloom.a;
    Out.vColor = float4(finalColor, 1.0f);

    return Out;
}

PS_OUT PS_BACKCOPY(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;
    Out.vColor = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    return Out;
}

float3 ReconstructViewPos(float2 uv, float depth)
{
    float4 ndc;
    ndc.xy = uv * 2.0f - 1.0f;
    ndc.z = depth;
    ndc.w = 1.0f;

    float4 viewPos = mul(ndc, g_ProjMatrixInv);
    return viewPos.xyz / viewPos.w;
}

PS_OUT PS_SSAO(PS_IN In)
{
    PS_OUT Out;

    float Radius = 0.7f; // 중간 정도 반경
    float Bias = 0.03f;
    int SampleCount = 16; // 고정 또는 슬라이더 조정

    float depth = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord).r;

    // 스카이박스(depth == 1.0) 영역은 SSAO 불필요
    if (depth >= 0.9999f)
    {
        Out.vColor = float4(0.0f, 0.0f, 0.0f, 1.0f);
        return Out;
    }

    //float3 normal = g_CompositedTexture.Sample(g_LinearClampSampler, In.vTexcoord).rgb * 2.0f - 1.0f;
    float3 worldNormal = normalize(g_CompositedTexture.Sample(g_LinearClampSampler, In.vTexcoord).rgb);
    float3 normal = normalize(mul((float3x3) g_ViewMatrix, worldNormal));
    float3 pos = ReconstructViewPos(In.vTexcoord, depth);

    // Random vector for sample kernel rotation
    // 픽셀 스크린 좌표(SV_POSITION)를 사용해 타일 패턴 없는 랜덤 인덱스 생성
    int px = (int) In.vPosition.x;
    int py = (int) In.vPosition.y;
    int iRand = (px + py * 7 + px * py * 3) & 15; // 0~15
    float3 rand = normalize(g_vRandom[iRand].rgb);

    // Create TBN matrix (Tangent, Bitangent, Normal)
    float3 tangent = normalize(rand - normal * dot(rand, normal));
    float3 bitangent = cross(normal, tangent);
    float3x3 TBN = float3x3(tangent, bitangent, normal);

    // 깊이에 따라 스케일을 구함
    float MinRadius = 0.02f;
    float MaxRadius = 0.8f;
    float FarDistance = 10.0f;
    float scale = saturate(pos.z / FarDistance);
    scale = pow(scale, 0.5f); // 비선형 스케일, 가까운 z에서 반경이 확 줄어듦

    // 최종 반경
    float dynamicRadius = lerp(MinRadius, MaxRadius, scale);
    float adaptiveBias = Bias + pos.z * 0.01f;

    float occlusion = 0.0f;
    for (int i = 0; i < SampleCount; ++i)
    {
        // 법선 반구 보장: TBN의 normal 방향(z축)이 양수가 되도록 z 성분 절댓값 취함
        float3 kernel = g_vRandom[i];
        kernel.z = abs(kernel.z);
        float3 sampleVec = mul(TBN, kernel);
        float3 samplePos = pos + sampleVec * dynamicRadius;

        float4 offset = mul(float4(samplePos, 1.0f), g_ProjMatrix);
        offset.xyz /= offset.w;
        float2 sampleUV = offset.xy * 0.5f + 0.5f;

        if (any(sampleUV < 0.0f) || any(sampleUV > 1.0f))
            continue;

        float sampleDepth = g_BackBufferTexture.Sample(g_LinearClampSampler, sampleUV).r;
        float3 sampleViewPos = ReconstructViewPos(sampleUV, sampleDepth);
        float3 sampleWorldNormal = normalize(g_CompositedTexture.Sample(g_LinearClampSampler, sampleUV).rgb);
        float3 sampleNormal = normalize(mul((float3x3) g_ViewMatrix, sampleWorldNormal));

        float similarity = dot(normal, sampleNormal);
        if (similarity > 0.99f)
            continue;

        // 샘플이 radius 범위 안에 있을수록 1, 멀수록 0 (반전되어 있던 식 수정)
        float rangeCheck = smoothstep(1.0f, 0.0f, abs(pos.z - sampleViewPos.z) / dynamicRadius);
        if (sampleViewPos.z <= samplePos.z - adaptiveBias)
            occlusion += rangeCheck;
    }

    occlusion = occlusion / SampleCount;
    occlusion = pow(occlusion, 0.7f); // 감마 보정: 중간 톤 이하를 강조
    occlusion *= saturate((pos.z - 0.2f) / 1.0f); // z가 0.2m보다 작으면 서서히 제거

    Out.vColor = float4(occlusion.xxx, 1.0f);

    return Out;
}

PS_OUT PS_ADD(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float4 color1 = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    float4 color2 = g_CompositedTexture.Sample(g_LinearClampSampler, In.vTexcoord);

    float4 result = saturate(color1 + color2);
    Out.vColor = result;

    return Out;
}

PS_OUT PS_ALPHA_ADD(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float4 color = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    float4 mono = g_MonoTexture.Sample(g_LinearClampSampler, In.vTexcoord);

    float4 result = color;
    result.a = min(1.0f, color.a + mono.x);
    Out.vColor = result;

    return Out;
}

PS_OUT PS_FOG(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float4 baseColor = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    float4 depthRT = g_CompositedTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    float depth = depthRT.g;
    float depthDist = depth * 500.0f; // 0~500

    float rawRate = saturate((depthDist - g_StartPoint) / max(0.0001f, g_DestPoint - g_StartPoint));
    float rate = rawRate * (1 - step(1.0f, depth));

    // g_Strength : 0~1값. ex 0.2라면 아무리 Fog가 짙어도 앞이 상당히 잘보이는 안개
    float4 result = lerp(baseColor, g_Color, g_Strength * rate);
    Out.vColor = result;

    return Out;
}

// DownSampling을 기준으로 블러를 하는 기법입니다.
PS_OUT PS_KAWASE_BLUR(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 texel = 1.0f / g_ViewportSize;

    // 1. PointSampler로 섞이는 것을 방지하여 더 Rough 한 블러를 지향합니다. (2)를 위해서도 필요합니다.
    float4 left = g_BackBufferTexture.Sample(g_PointSampler_clamp, In.vTexcoord + float2(-texel.x, 0));
    float4 right = g_BackBufferTexture.Sample(g_PointSampler_clamp, In.vTexcoord + float2(texel.x, 0));
    float4 bottom = g_BackBufferTexture.Sample(g_PointSampler_clamp, In.vTexcoord + float2(0, -texel.y));
    float4 top = g_BackBufferTexture.Sample(g_PointSampler_clamp, In.vTexcoord + float2(0, texel.y));

    // 2. 색의 평균값을 냅니다. 알파가 0이라면, 색은 (0,0,0)으로 상정하고 평균값을 내는데 포함시키지 않습니다.
    // 만약 색이 (0,0,0)으로 상정되지 않는다면 left * step(1e-5, left*a) 로 색을 0,0,0으로 죽이는게 좋겠습니다.
    uint size = step(1e-5, left.a) + step(1e-5, right.a) + step(1e-5, bottom.a) + step(1e-5, top.a);
    float4 sum = left + right + bottom + top;
    float3 color = sum.xyz / max(1, size);

    // 평균값을 내는 색이 (0,0,0,0) 이라면, 검은색이 되지 않으면서 알파값은 죽여야하니 Color와 별개로 계산합니다.
    float alpha = sum.a / 4;

    Out.vColor = float4(color, alpha);
    return Out;
}

// 카와세블러를 응용하여, depth 차이가 난다면 색을 섞지 않기
PS_OUT PS_KAWASE_DEPTH_BLUR(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 texel = 1.0f / g_ViewportSize;

    float4 left = g_BackBufferTexture.Sample(g_PointSampler_clamp, In.vTexcoord + float2(-texel.x, 0));
    float4 right = g_BackBufferTexture.Sample(g_PointSampler_clamp, In.vTexcoord + float2(texel.x, 0));
    float4 bottom = g_BackBufferTexture.Sample(g_PointSampler_clamp, In.vTexcoord + float2(0, -texel.y));
    float4 top = g_BackBufferTexture.Sample(g_PointSampler_clamp, In.vTexcoord + float2(0, texel.y));

    // depth map. 실제 world 만치의 depth를 원한다면 500을 곱하기
    // - depth map은 계속 다운샘플링 되진 않지만, 1/texel 을 같이 사용하고, pointSampler 이므로 다운샘플링 된 depth map에서 가져오는 것과 유사하다
    float cDepth = g_DepthMap.Sample(g_PointSampler_clamp, In.vTexcoord).y;
    float lDepth = g_DepthMap.Sample(g_PointSampler_clamp, In.vTexcoord + float2(-texel.x, 0)).y;
    float rDepth = g_DepthMap.Sample(g_PointSampler_clamp, In.vTexcoord + float2(texel.x, 0)).y;
    float bDepth = g_DepthMap.Sample(g_PointSampler_clamp, In.vTexcoord + float2(0, -texel.y)).y;
    float tDepth = g_DepthMap.Sample(g_PointSampler_clamp, In.vTexcoord + float2(0, texel.y)).y;

    static float threshold = 0.003f; // depth 0.003 ≒ world 1.5f 수준, 연속 표면 블러 허용
    float lCheck = step(1e-5, left.a) * step(abs(cDepth - lDepth), threshold);
    float rCheck = step(1e-5, right.a) * step(abs(cDepth - rDepth), threshold);
    float bCheck = step(1e-5, bottom.a) * step(abs(cDepth - bDepth), threshold);
    float tCheck = step(1e-5, top.a) * step(abs(cDepth - tDepth), threshold);

    uint size = lCheck + rCheck + bCheck + tCheck;
    float4 sum = (lCheck * left) + (rCheck * right) + (bCheck * bottom) + (tCheck * top);
    float4 color = sum / max(1, size);

    Out.vColor = color;
    return Out;
}

PS_OUT PS_LERP(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float4 base = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    float4 target = g_CompositedTexture.Sample(g_LinearClampSampler, In.vTexcoord); // 그림자를 블러한 값

    Out.vColor = lerp(base, target, saturate(g_Strength));
    return Out;
}

PS_OUT PS_LERP_TOBACKBUFFER(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float4 base = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord);
    float4 target = g_CompositedTexture.Sample(g_LinearClampSampler, In.vTexcoord); // 그림자를 블러한 값

    Out.vColor = lerp(base, saturate(target), target.a);
    return Out;
}

PS_OUT PS_ScreenDistortion_Wave(PS_IN input)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 center = float2(0.5f, 0.5f);
    float2 dir = input.vTexcoord - center;
    float dist = length(dir);

    // 웨이브 연산: 중심에서 퍼지는 느낌
    float wave = sin(dist * 40.0 - g_fTime * 10.0) * 0.01;

    // falloff을 너가 전달한 파라미터로 대체
    float falloff = smoothstep(g_fFalloffStart, g_fFalloffEnd, dist); // 점점 fade

    float2 safeDir = (dist > 0.0001f) ? (dir / dist) : float2(0.0f, 0.0f);
    float2 offset = safeDir * wave * falloff * g_fDistortionPower;

    float2 uv = clamp(input.vTexcoord + offset, 0.0, 1.0);
    Out.vColor = g_BackBufferTexture.Sample(g_LinearSampler, uv);

    return Out;
}

PS_OUT PS_ScreenDistortion_Slash(PS_IN input)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 uv = input.vTexcoord;
    float2 center = float2(0.5f, 0.5f);
    float2 dirToUV = uv - center;

    float2 finalOffset = float2(0.0f, 0.0f);
    float finalHighlight = 0.0f; // 누적 흰색 강조

    float slashDuration = 1.2f;
    float2 dirs[5] =
    {
        normalize(float2(1.0f, 0.0f)),
        normalize(float2(0.5f, 0.866f)),
        normalize(float2(-0.5f, 0.866f)),
        normalize(float2(-1.0f, 0.0f)),
        normalize(float2(0.0f, -1.0f))
    };

    float2 centers[5] =
    {
        float2(-0.3f, -0.3f), // dir 기준 거리 + side 이동도 함께 조절 가능
        float2(0.15f, -0.2f),
        float2(-0.15f, -0.15f),
        float2(0.4f, 0.2f),
        float2(0.5f, 0.3f)
    };

    for (int i = 0; i < 5; ++i)
    {
        float startTime = 2.0f - (i * 0.3f);
        float elapsed = startTime - g_fTime;

        if (elapsed >= 0.0f && elapsed <= slashDuration)
        {
            float2 dir = dirs[i];

            // 슬래시 축에 수직한 방향으로 거리 측정
            float2 perpendicular = float2(-dir.y, dir.x);
            float2 centerOrigin = center + dir * centers[i].x + perpendicular * centers[i].y;

            float2 slashCenter = centerOrigin + dir * (elapsed * 0.2f); // dir 방향으로 이동된 현재 중심
            // 현재 픽셀에서 슬래시 중심까지 거리
            float2 toSlash = uv - slashCenter;

            float distToSlash = abs(dot(toSlash, perpendicular));

            float slashFade = smoothstep(0.02f, 0.0f, distToSlash);
            float wave = 0.003f;

            float2 offset = dir * 0.4f * slashFade;

            float dist = length(dirToUV);
            float falloff = smoothstep(0.8f, 0.0f, dist);
            offset *= falloff;

            finalOffset += offset;

            // 흰색 강조도 dir 방향으로 따라가게
            float lineFade = smoothstep(0.01f, 0.0f, distToSlash);
            float fadeOut = 1.0f - saturate(elapsed / slashDuration);
            float lineHighlight = lineFade * fadeOut * falloff;
            finalHighlight += lineHighlight;
        }
    }

    finalHighlight = saturate(finalHighlight); // 0 ~ 1

    float2 distortedUV = clamp(uv + finalOffset, 0.0f, 1.0f);
    float4 baseColor = g_BackBufferTexture.Sample(g_LinearSampler, distortedUV);

    // baseColor 위에 흰색을 부드럽게 섞기
    Out.vColor = lerp(baseColor, float4(1.0f, 1.0f, 1.0f, 1.0f), finalHighlight);
    return Out;
}

PS_OUT PS_ScreenDistortion_Default(PS_IN input)
{
    PS_OUT Out = (PS_OUT) 0;

    float2 uv = input.vTexcoord;

    // 마스크 텍스처에서 중심 강조 부분 추출
    float mask = g_DistortionMaskTexture.Sample(g_LinearSampler, uv).r; // 0~1 범위

    // 디스토션 offset 계산 (움직이는 파동)
    float wave = sin(uv.y * 100.0f + g_fTime * 20.0f) * 0.01f;

    float2 offset = float2(wave, 0.0f) * g_fDistortionPower;

    // 마스크 값으로 디스토션 양 제한
    float2 distortedUV = clamp(uv + offset * mask, 0.0f, 1.0f);

    // 최종 텍스처 샘플링
    float4 color = g_BackBufferTexture.Sample(g_LinearSampler, distortedUV);
    Out.vColor = color;
    return Out;
}

PS_OUT PS_SPREAD(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    // 컬러가 없는곳은 (0,0,0,0)으로 생각
    // 컬러는 유지하면서
    float4 color = float4(0, 0, 0, 0);
    float2 offset = float2(1 / g_ViewportSize.x, 1 / g_ViewportSize.y);

    int radius = 4;

    float cnt = 0;
    float4 colorSum = float4(0, 0, 0, 0);
    for (int y = -radius; y <= radius; ++y)
    {
        for (int x = -radius; x <= radius; ++x)
        {
            float4 target = g_BackBufferTexture.Sample(g_LinearClampSampler, In.vTexcoord + float2(x, y) * offset);
            float mask = step(0.001f, target.a);
            colorSum += mask * target;
            cnt += mask;
        }
    }

    color = colorSum / max(1.0f, cnt);

    Out.vColor = color;

    return Out;
}

technique11 DefaultTechnique
{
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

    pass BrightPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        PixelShader = compile ps_5_0 PS_MAIN_BRIGHTPASS();
    }

    pass Composite
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        PixelShader = compile ps_5_0 PS_MAIN_COMPOSITE();
    }

    pass CopyRT
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        PixelShader = compile ps_5_0 PS_BACKCOPY();
    }

    pass SSAO
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        PixelShader = compile ps_5_0 PS_SSAO();
    }

    pass Add
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        PixelShader = compile ps_5_0 PS_ADD();
    }

    pass Fog
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        PixelShader = compile ps_5_0 PS_FOG();
    }

    pass KawaseBlur
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        PixelShader = compile ps_5_0 PS_KAWASE_BLUR();
    }

    pass Lerp
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_LERP();
    }

    pass AlphaAdd
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_ALPHA_ADD();
    }

    pass Lerp_ToBackBuffer
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_LERP_TOBACKBUFFER();
    }

    pass KawaseBlur_Depth
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        PixelShader = compile ps_5_0 PS_KAWASE_DEPTH_BLUR();
    }

    pass ScreenDistortionWave
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        PixelShader = compile ps_5_0 PS_ScreenDistortion_Wave();
    }

    pass ScreenDistortionSlash
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        PixelShader = compile ps_5_0 PS_ScreenDistortion_Slash();
    }

    pass ScreenDistortionDefault
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        PixelShader = compile ps_5_0 PS_ScreenDistortion_Default();
    }

    pass Spread
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        PixelShader = compile ps_5_0 PS_SPREAD();
    }

}
