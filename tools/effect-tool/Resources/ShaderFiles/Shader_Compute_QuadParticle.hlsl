uint g_iInstanceCount;

float g_fDeltaTime;

struct QUAD_PARTICLE_ATRRIBUTE
{
    float4x4 matWorld; // 위치, 회전, 스케일이 포함된 월드 행렬

    float4 startColor; // 시작 색상
    float4 endColor; // 종료 색상

    float lifetime;
    float maxLifetime;

    float3 vRotation; // XYZ 회전값 (라디안) ← 기존 단일 rotation 제거
    float3 vAngularVelocity; // 회전 속도 (축마다 따로 두려면 _float3으로)

    float3 vVelocity; // 방향 포함 속도 벡터
    float3 vAcceleration; // 추가: 가속도 (중력 포함)

    float speed; // 속도 (velocity 대신 사용할 경우)
    float2 size;
};

cbuffer CB_QUAD_SPAWN_DESC : register(b0)
{
    float3 OriginMin; // 스폰 위치 최소
    float3 OriginMax; // 스폰 위치 최대

    float3 VelocityMin; // 초기 속도 최소
    float3 VelocityMax; // 초기 속도 최대

    float3 AccelMin; // 가속도 최소
    float3 AccelMax; // 가속도 최대

    float3 RotationMin; // XYZ 회전 최소값
    float3 RotationMax; // XYZ 회전 최대값

    float3 AngularVelMin; // 회전속도 최소
    float3 AngularVelMax; // 회전속도 최대

    float4 ColorMin; // 색상 최소
    float4 ColorMax; // 색상 최대

    float2 SizeMin;
    float2 SizeMax;

    float SpeedMin; // 속도 최소
    float SpeedMax; // 속도 최대

    float LifetimeMin;
    float LifetimeMax;
};

float RandomFloat(float3 seed, float minVal, float maxVal)
{
    float hash = frac(sin(dot(seed, float3(12.9898, 78.233, 37.719))) * 43758.5453);
    return lerp(minVal, maxVal, hash);
}

float4x4 QuaternionToMatrix(float4 q)
{
    float x = q.x, y = q.y, z = q.z, w = q.w;

    float xx = x * x;
    float yy = y * y;
    float zz = z * z;

    float xy = x * y;
    float xz = x * z;
    float yz = y * z;

    float wx = w * x;
    float wy = w * y;
    float wz = w * z;

    return float4x4(
        1.0f - 2.0f * (yy + zz), 2.0f * (xy + wz), 2.0f * (xz - wy), 0.0f,
        2.0f * (xy - wz), 1.0f - 2.0f * (xx + zz), 2.0f * (yz + wx), 0.0f,
        2.0f * (xz + wy), 2.0f * (yz - wx), 1.0f - 2.0f * (xx + yy), 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    );
}

float4 EulerToQuaternion(float3 angles)
{
    float cx = cos(angles.x * 0.5f);
    float sx = sin(angles.x * 0.5f);
    float cy = cos(angles.y * 0.5f);
    float sy = sin(angles.y * 0.5f);
    float cz = cos(angles.z * 0.5f);
    float sz = sin(angles.z * 0.5f);

    float4 q;
    q.w = cx * cy * cz + sx * sy * sz;
    q.x = sx * cy * cz - cx * sy * sz;
    q.y = cx * sy * cz + sx * cy * sz;
    q.z = cx * cy * sz - sx * sy * cz;

    return q;
}

// 스케일 행렬 생성
float4x4 Scale(float2 s)
{
    return float4x4(
        s.x, 0, 0, 0,
        0, s.y, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    );
}

// 위치 행렬 생성
float4x4 Translation(float3 t)
{
    return float4x4(
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        t.x, t.y, t.z, 1
    );
}
// === 공통 상수 및 구조체 정의 생략 ===
// RWStructuredBuffer는 동일
RWStructuredBuffer<QUAD_PARTICLE_ATRRIBUTE> g_Particles : register(u0);

[numthreads(256, 1, 1)]
void CS_MAIN(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= g_iInstanceCount)
        return;

    QUAD_PARTICLE_ATRRIBUTE p = g_Particles[DTid.x];

    // 1. 수명 업데이트
    p.lifetime += g_fDeltaTime;

    // 2. 회전, 속도 갱신
    p.vRotation += p.vAngularVelocity * g_fDeltaTime;
    p.vVelocity += p.vAcceleration * g_fDeltaTime;

    // 3. 위치 갱신
    float3 currentPos = float3(p.matWorld._41, p.matWorld._42, p.matWorld._43);
    float len = length(p.vVelocity);
    if (len > 0.0001f && all(isfinite(p.vVelocity)))
    {
        float3 dir = normalize(p.vVelocity);
        currentPos += dir * p.speed * g_fDeltaTime;
    }

    // 5. 월드 행렬 재계산
    float4 quat = EulerToQuaternion(p.vRotation);
    float4x4 mRot = QuaternionToMatrix(quat);
    float4x4 mScale = Scale(p.size);
    float4x4 mTrans = Translation(currentPos);
    p.matWorld = mul(mScale, mul(mRot, mTrans));

    // 6. 파티클 저장
    g_Particles[DTid.x] = p;
}

[numthreads(256, 1, 1)]
void CS_FOR_LOOP(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= g_iInstanceCount)
        return;

    QUAD_PARTICLE_ATRRIBUTE p = g_Particles[DTid.x];

    p.lifetime += g_fDeltaTime;
    p.vRotation += p.vAngularVelocity * g_fDeltaTime;
    p.vVelocity += p.vAcceleration * g_fDeltaTime;

    float3 currentPos = float3(p.matWorld._41, p.matWorld._42, p.matWorld._43);

    float len = length(p.vVelocity);
    if (len > 0.0001f && all(isfinite(p.vVelocity)))
    {
        float3 dir = normalize(p.vVelocity);
        currentPos += dir * p.speed * g_fDeltaTime;
    }

    if (p.lifetime >= p.maxLifetime)
    {
        float3 seed = float3(DTid.x, g_fDeltaTime, currentPos.x + p.lifetime);

        float3 pos = float3(
            RandomFloat(seed + float3(1, 0, 0), OriginMin.x, OriginMax.x),
            RandomFloat(seed + float3(2, 0, 0), OriginMin.y, OriginMax.y),
            RandomFloat(seed + float3(3, 0, 0), OriginMin.z, OriginMax.z)
        );

        p.vRotation = float3(
            RandomFloat(seed + 4.0f, RotationMin.x, RotationMax.x),
            RandomFloat(seed + 5.0f, RotationMin.y, RotationMax.y),
            RandomFloat(seed + 6.0f, RotationMin.z, RotationMax.z)
        );

        p.vAngularVelocity = float3(
            RandomFloat(seed + 7.0f, AngularVelMin.x, AngularVelMax.x),
            RandomFloat(seed + 8.0f, AngularVelMin.y, AngularVelMax.y),
            RandomFloat(seed + 9.0f, AngularVelMin.z, AngularVelMax.z)
        );

        p.vVelocity = float3(
            RandomFloat(seed + 10.0f, VelocityMin.x, VelocityMax.x),
            RandomFloat(seed + 11.0f, VelocityMin.y, VelocityMax.y),
            RandomFloat(seed + 12.0f, VelocityMin.z, VelocityMax.z)
        );

        p.vAcceleration = float3(
            RandomFloat(seed + 13.0f, AccelMin.x, AccelMax.x),
            RandomFloat(seed + 14.0f, AccelMin.y, AccelMax.y),
            RandomFloat(seed + 15.0f, AccelMin.z, AccelMax.z)
        );

        p.startColor = ColorMin;
        p.endColor = ColorMax;

        p.size = float2(
            RandomFloat(seed + 20.1f, SizeMin.x, SizeMax.x),
            RandomFloat(seed + 20.2f, SizeMin.y, SizeMax.y)
        );

        p.speed = RandomFloat(seed + 21.0f, SpeedMin, SpeedMax);
        p.lifetime = 0.0f;
        p.maxLifetime = RandomFloat(seed + 22.0f, LifetimeMin, LifetimeMax);

        currentPos = pos;
    }

    float4 quat = EulerToQuaternion(p.vRotation);
    float4x4 mRot = QuaternionToMatrix(quat);
    float4x4 mScale = Scale(p.size);
    float4x4 mTrans = Translation(currentPos);
    p.matWorld = mul(mScale, mul(mRot, mTrans));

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
