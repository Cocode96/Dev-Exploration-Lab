uint g_iInstanceCount;
float g_fDeltaTime;

struct POINT_PARTICLE_ATRIBUTE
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

cbuffer CB_POINT_SPAWN_DESC : register(b0)
{
    float3 OriginMin;
    float3 OriginMax;

    float3 velocityMin;
    float3 velocityMax;

    float3 accelerationMin;
    float3 accelerationMax;

    float4 startColor;
    float4 endColor;

    float startAlpha;
    float endAlpha;

    float2 startSize;
    float2 endSize;

    float lifetimeMin;
    float lifetimeMax;

    float speedMin;
    float speedMax;
};

float RandomFloat(float3 seed, float minVal, float maxVal)
{
    float hash = frac(sin(dot(seed, float3(12.9898, 78.233, 37.719))) * 43758.5453);
    return lerp(minVal, maxVal, hash);
}

bool IsValidFloat(float3 v)
{
    return all(isfinite(v));
}

// 파티클 버퍼
RWStructuredBuffer<POINT_PARTICLE_ATRIBUTE> g_Particles : register(u0);

// xyz 스레드거든? 근데이게 언제쓰는게좋은가? 3d texture를 uv  매핑할때 쓰는게좋다
// 32*32*32 = 32768
// 32,32,32 =  32768
[numthreads(256, 1, 1)]
void CS_MAIN(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= g_iInstanceCount)
        return;

    POINT_PARTICLE_ATRIBUTE p = g_Particles[DTid.x];

    // 수명 증가
    p.lifetime += g_fDeltaTime;

    // 이동 계산 전 NaN 방지
    if (IsValidFloat(p.velocity) && IsValidFloat(p.acceleration) && isfinite(p.speed))
    {
        p.velocity += p.acceleration * g_fDeltaTime;

        float velocityLength = length(p.velocity);
        if (velocityLength > 0.0001f)
        {
            float3 dir = p.velocity / velocityLength;
            p.position += dir * p.speed * g_fDeltaTime;
        }
    }
    else
    {
    // 비정상 데이터 방지용 fallback
        p.velocity = float3(0, 0, 0);
        p.position = float3(0, 0, 0);
    }

    // 생존 시간 초과 시 초기화
    if (p.lifetime >= p.maxLifetime)
    {
        p.lifetime = p.maxLifetime + 999.f;
    }

    g_Particles[DTid.x] = p;
}

[numthreads(256, 1, 1)]
void CS_FOR_LOOP(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= g_iInstanceCount)
        return;

    POINT_PARTICLE_ATRIBUTE p = g_Particles[DTid.x];

    // 수명 증가
    p.lifetime += g_fDeltaTime;

    // 이동 및 회전
    // 이동 계산 전 NaN 방지
    if (IsValidFloat(p.velocity) && IsValidFloat(p.acceleration) && isfinite(p.speed))
    {
        p.velocity += p.acceleration * g_fDeltaTime;

        float velocityLength = length(p.velocity);
        if (velocityLength > 0.0001f)
        {
            float3 dir = p.velocity / velocityLength;
            p.position += dir * p.speed * g_fDeltaTime;
        }
    }
    else
    {
    // 비정상 데이터 방지용 fallback
        p.velocity = float3(0, 0, 0);
        p.position = float3(0, 0, 0);
    }

    if (p.lifetime >= p.maxLifetime)
    {
        float3 seed = float3(DTid.x, g_fDeltaTime, p.position.x + p.lifetime);

        p.position = float3(
            RandomFloat(seed + float3(1, 0, 0), OriginMin.x, OriginMax.x),
            RandomFloat(seed + float3(2, 0, 0), OriginMin.y, OriginMax.y),
            RandomFloat(seed + float3(3, 0, 0), OriginMin.z, OriginMax.z)
        );

        p.velocity = float3(
        RandomFloat(seed + 4.0f, velocityMin.x, velocityMax.x),
        RandomFloat(seed + 5.0f, velocityMin.y, velocityMax.y),
        RandomFloat(seed + 6.0f, velocityMin.z, velocityMax.z)
        );

        p.acceleration = float3(
        RandomFloat(seed + 7.0f, accelerationMin.x, accelerationMax.x),
        RandomFloat(seed + 8.0f, accelerationMin.y, accelerationMax.y),
        RandomFloat(seed + 9.0f, accelerationMin.z, accelerationMax.z)
        );

        p.startColor = startColor;
        p.endColor = endColor;

        p.startSize = startSize;
        p.endSize = endSize;

        p.lifetime = 0.0f;
        p.maxLifetime = RandomFloat(seed + 10.0f, lifetimeMin, lifetimeMax);

        p.speed = RandomFloat(seed + 11.0f, speedMin, speedMax);
    }

    g_Particles[DTid.x] = p;
}

technique11 DefaultTechnique
{
    pass PointParticle
    {
        ComputeShader = compile cs_5_0 CS_MAIN();
    }

    pass ForLoopParticle
    {
        ComputeShader = compile cs_5_0 CS_FOR_LOOP();
    }
}
