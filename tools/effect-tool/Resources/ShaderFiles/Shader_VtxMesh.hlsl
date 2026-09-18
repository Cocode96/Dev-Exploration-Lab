#include "Engine_Shader_Defines.hlsli"

matrix g_WorldMatrix, g_ViewMatrix, g_ProjMatrix;
matrix g_ViewMatrixInv, g_ProjMatrixInv;

uint g_guid;

Texture2D maskingTexture, greenTexture, cyanTexture, blueTexture, g_DepthTexture;
Texture2D g_DiffuseTexture, g_NormalTexture;

float farZ = 500.0f, outerValue1 = 0.0f, cameraDistance = 0.0f;
matrix windMatrix;
matrix multifulWindMatrix[256] = { (matrix[256])0 };
float heightInfomation;

struct InstanceData
{
    row_major matrix worldMatrix;
    float3 aabbMin;
    float3 aabbMax;
};

unsigned int INSTANCE_COUNT;
StructuredBuffer<InstanceData> g_InstanceData : register(t0);
StructuredBuffer<uint> g_InstanceIndexData : register(t1);
//StructuredBuffer<InstanceData> g_InstanceData;
AppendStructuredBuffer<uint> g_VisibleList : register(u0);

//cbuffer FrustumCB : register(b0)
matrix viewProjMatrix;
float3 cameraPosition;
float lodDistance;

//cbuffer CameraBuffer : register(b1)
float3 targetPosition;
float g_CullDistance;
float4 g_MaskValue;
float4 g_Attribute;

// Water
float g_fWaterEdge;
float g_fWaterAlpha;

float thresholdMatrix[16] = { 0.0 / 16, 8.0 / 16, 2.0 / 16, 10.0 / 16, 12.0 / 16, 4.0 / 16, 14.0 / 16, 6.0 / 16, 3.0 / 16, 11.0 / 16, 1.0 / 16, 9.0 / 16, 15.0 / 16, 7.0 / 16, 13.0 / 16, 5.0 / 16 };

float dither4x4(int2 pos)
{
    int x = pos.x & 3;
    int y = pos.y & 3;

    // 4x4 Bayer Matrix normalized [0, 1)
    //float thresholdMatrix[16] =
    //{
    //    0.0 / 16, 8.0 / 16, 2.0 / 16, 10.0 / 16,
    //    12.0 / 16, 4.0 / 16, 14.0 / 16, 6.0 / 16,
    //    3.0 / 16, 11.0 / 16, 1.0 / 16, 9.0 / 16,
    //    15.0 / 16, 7.0 / 16, 13.0 / 16, 5.0 / 16
    //};

    return thresholdMatrix[y * 4 + x];
}

bool IsAABBInsideFrustum(float3 min, float3 max, matrix worldMatrix)
{
    Matrix viewProjectionMatrix = mul(g_ViewMatrix, g_ProjMatrix);

    float3 corners[8] =
    {
        mul(float4(min.x, min.y, min.z, 1.0f), worldMatrix).xyz,
        mul(float4(max.x, min.y, min.z, 1.0f), worldMatrix).xyz,
        mul(float4(min.x, max.y, min.z, 1.0f), worldMatrix).xyz,
        mul(float4(max.x, max.y, min.z, 1.0f), worldMatrix).xyz,
        mul(float4(min.x, min.y, max.z, 1.0f), worldMatrix).xyz,
        mul(float4(max.x, min.y, max.z, 1.0f), worldMatrix).xyz,
        mul(float4(min.x, max.y, max.z, 1.0f), worldMatrix).xyz,
        mul(float4(max.x, max.y, max.z, 1.0f), worldMatrix).xyz,
    };

    [unroll]
    for (int i = 0; i < 8; ++i)
    {
        float4 clip = mul(float4(corners[i], 1.0f), viewProjectionMatrix);
        if (abs(clip.x) <= clip.w && abs(clip.y) <= clip.w && clip.z >= 0 && clip.z <= clip.w)
            return true;
    }

    return false;
}

bool IsOccluded(float3 worldPos, matrix viewProjMatrix)
{
    float4 clip = mul(float4(worldPos, 1.0f), viewProjMatrix);
    if (clip.w == 0.0f)
        return true;

    float2 ndc = clip.xy / clip.w;
    float2 uv = ndc * 0.5f + 0.5f;

    if (uv.x < 0 || uv.x > 1 || uv.y < 0 || uv.y > 1)
        return true;

    float projectedDepth = clip.z / clip.w;

    float4 sceneDepth = g_DepthTexture.SampleLevel(g_LinearClampSampler, uv, 0.0f);

    return projectedDepth < sceneDepth.x - 0.00001f;
}

bool IsOccluded(float3 minValue, float3 maxValue, matrix worldMatrix)
{
    matrix viewProj = mul(g_ViewMatrix, g_ProjMatrix);

    // AABB → World → Clip → NDC → Screen space
    float3 corners[8] =
    {
        mul(float4(minValue.x, minValue.y, minValue.z, 1.0f), worldMatrix).xyz,
        mul(float4(maxValue.x, minValue.y, minValue.z, 1.0f), worldMatrix).xyz,
        mul(float4(minValue.x, maxValue.y, minValue.z, 1.0f), worldMatrix).xyz,
        mul(float4(maxValue.x, maxValue.y, minValue.z, 1.0f), worldMatrix).xyz,
        mul(float4(minValue.x, minValue.y, maxValue.z, 1.0f), worldMatrix).xyz,
        mul(float4(maxValue.x, minValue.y, maxValue.z, 1.0f), worldMatrix).xyz,
        mul(float4(minValue.x, maxValue.y, maxValue.z, 1.0f), worldMatrix).xyz,
        mul(float4(maxValue.x, maxValue.y, maxValue.z, 1.0f), worldMatrix).xyz,
    };

    float2 minUV = float2(1.0f, 1.0f);
    float2 maxUV = float2(0.0f, 0.0f);

    float minDepth = 1.0f;
    float maxDepth = 0.0f;

    // AABB → NDC → Screen space rectangle
    int outBounds = 0;
    for (int i = 0; i < 8; ++i)
    {
        float4 clipPos = mul(float4(corners[i], 1.0f), viewProj);
        if (clipPos.w <= 0.0f)
            continue;

        if (abs(clipPos.x) > clipPos.w || abs(clipPos.y) > clipPos.w || clipPos.z < 0 || clipPos.z > clipPos.w)
            outBounds++;

        float3 ndcPos = clipPos.xyz / clipPos.w;

        ndcPos.xy = clamp(ndcPos.xy, -1.0f, 1.0f);

        float2 uv = ndcPos.xy * 0.5f + 0.5f;
        uv.y = 1.0f - uv.y;

        minUV = min(minUV, uv);
        maxUV = max(maxUV, uv);

        float cameraZ = abs(clipPos.w);
        minDepth = min(minDepth, cameraZ / farZ);
        maxDepth = max(maxDepth, cameraZ / farZ);
    }
    if (outBounds == 8)
        return true;

    float2 rectSize = maxUV - minUV;
    if (rectSize.x < 0.001f || rectSize.y < 0.001f)
        return false;

    const int sampleSteps = 4;
    float2 stepSize = (maxUV - minUV) / sampleSteps;

    for (int y = 0; y <= sampleSteps; ++y)
    {
        for (int x = 0; x <= sampleSteps; ++x)
        {
            float2 uv = minUV + stepSize * float2(x, y);

            uv = clamp(uv, float2(0.f, 0.f), float2(1.f, 1.f));

            float4 depthData = g_DepthTexture.SampleLevel(g_LinearClampSampler, uv, 0.0f);
            float sampleCameraZ = depthData.y * farZ;

            if (minDepth < sampleCameraZ - 0.001f)
            {
                return false;
            }
        }
    }

    return true; // occluded
}

[numthreads(128, 1, 1)]
void CS_AABBtoFrustum_Main(uint3 DTid : SV_DispatchThreadID)
{
    uint id = DTid.x;

    if (id >= INSTANCE_COUNT)
        return;

    InstanceData data = g_InstanceData[id];

    if (IsAABBInsideFrustum(data.aabbMin, data.aabbMax, data.worldMatrix))
    {
        // 살아있는 인스턴스 ID를 Append
        g_VisibleList.Append(id);
    }
}
[numthreads(128, 1, 1)]
void CS_AABBtoDepth_Main(uint3 DTid : SV_DispatchThreadID)
{
    uint id = DTid.x;
    if (id >= INSTANCE_COUNT)
        return;

    InstanceData data = g_InstanceData[id];

    float3 center = (data.aabbMin + data.aabbMax) * 0.5f;
    center = mul(float4(center, 1.0f), data.worldMatrix).xyz;

    if (!IsOccluded(center, viewProjMatrix))
    {
        g_VisibleList.Append(id);
    }
}
[numthreads(128, 1, 1)]
void CS_DistanceCalculate_Main(uint3 DTid : SV_DispatchThreadID)
{
    uint id = DTid.x;
    if (id >= INSTANCE_COUNT)
        return;

    InstanceData inst = g_InstanceData[id];

    float3 center = (inst.aabbMin + inst.aabbMax) * 0.5f;
    center = mul(float4(center, 1.0f), inst.worldMatrix).xyz;

    float dist = distance(targetPosition, center);

    if (dist < g_CullDistance)
    {
        g_VisibleList.Append(id);
    }
}
[numthreads(128, 1, 1)]
void CS_AABBtoFrustumDepth_Main(uint3 DTid : SV_DispatchThreadID)
{
    uint id = DTid.x;
    if (id >= INSTANCE_COUNT)
        return;

    InstanceData data = g_InstanceData[id];

    if (!IsOccluded(data.aabbMin, data.aabbMax, data.worldMatrix))
    {
        g_VisibleList.Append(id);
    }
}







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
    float4 vNormal : NORMAL;
    float4 vTangent : TANGENT;
    float4 vBinormal : BINORMAL;
    float2 vTexcoord : TEXCOORD0;
    float4 vWorldPos : TEXCOORD1;
    float4 vProjPos : TEXCOORD2;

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
    Out.vNormal = normalize(mul(vector(In.vNormal, 0.f), g_WorldMatrix));
    Out.vTangent = normalize(mul(vector(In.vTangent, 0.f), g_WorldMatrix));
    Out.vBinormal = vector(normalize(cross(Out.vNormal.xyz, Out.vTangent.xyz)), 0.f);
    Out.vTexcoord = In.vTexcoord;
    Out.vWorldPos = mul(vector(In.vPosition, 1.f), g_WorldMatrix);
    Out.vProjPos = Out.vPosition;

    return Out;
}

VS_OUT VS_Instanced_MAIN(VS_IN In, uint instanceID : SV_InstanceID)
{
    InstanceData data = g_InstanceData[g_InstanceIndexData[instanceID]];

    VS_OUT Out = (VS_OUT) 0;

    matrix matWV, matWVP;

    matWV = mul(data.worldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    Out.vPosition = mul(vector(In.vPosition, 1.f), matWVP);
    Out.vNormal = normalize(mul(vector(In.vNormal, 0.f), data.worldMatrix));
    Out.vTangent = normalize(mul(vector(In.vTangent, 0.f), data.worldMatrix));
    Out.vBinormal = vector(normalize(cross(Out.vNormal.xyz, Out.vTangent.xyz)), 0.f);
    Out.vTexcoord = In.vTexcoord;
    Out.vWorldPos = mul(vector(In.vPosition, 1.f), data.worldMatrix);
    Out.vProjPos = Out.vPosition;

    return Out;
}


float EaseInOutExpo(float t)
{
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return t < 0.5 ? pow(2.f, 20.f * t - 10.f) / 2.f : (2.f - pow(2.f, -20.f * t + 10.f)) * 0.5f;
}
float EaseInExpo(float t)
{
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return t == 0 ? 0 : pow(2.f, 10.f * t - 10.f);
}


VS_OUT VS_Instanced_MAIN_Second(VS_IN In, uint instanceID : SV_InstanceID)
{
    float instanceNumber = g_InstanceIndexData[instanceID];
    InstanceData data = g_InstanceData[instanceNumber];

    VS_OUT Out = (VS_OUT) 0;

    matrix matWV, matWVP;

    matrix wind = multifulWindMatrix[instanceNumber];

    if (wind._44 == 0.0f)
        wind = windMatrix;


    //float strength = wind._43 * 100.0f;
    float strength = wind._43;
    wind._43 = 0.0f;
    vector windAddition = mul(vector(0.f, 0.f, strength * EaseInExpo(In.vPosition.y / heightInfomation), 1.f), wind);
    windAddition /= windAddition.w;
    windAddition.w = 0.0f;

    matWV = mul(data.worldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    //Out.vPosition = mul(vector(In.vPosition, 1.f), matWVP);
    vector temPosition = vector(In.vPosition, 1.f) + windAddition;
    Out.vPosition = mul(temPosition, matWVP);
    Out.vNormal = normalize(mul(vector(In.vNormal, 0.f), data.worldMatrix));
    Out.vTangent = normalize(mul(vector(In.vTangent, 0.f), data.worldMatrix));
    Out.vBinormal = vector(normalize(cross(Out.vNormal.xyz, Out.vTangent.xyz)), 0.f);
    Out.vTexcoord = In.vTexcoord;
    Out.vWorldPos = mul(vector(In.vPosition, 1.f), data.worldMatrix);
    Out.vProjPos = Out.vPosition;

    return Out;
}

VS_OUT VS_Instanced_LessShade_MAIN(VS_IN In, uint instanceID : SV_InstanceID)
{
    InstanceData data = g_InstanceData[g_InstanceIndexData[instanceID]];

    VS_OUT Out = (VS_OUT) 0;

    matrix matWV, matWVP;

    matWV = mul(data.worldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    Out.vPosition = mul(vector(In.vPosition, 1.f), matWVP);
    Out.vNormal = normalize(mul(vector(normalize(lerp(In.vNormal, float3(0.0f, 1.0f, 0.0f), 0.95f)), 0.f), data.worldMatrix));
    Out.vTangent = normalize(mul(vector(In.vTangent, 0.f), data.worldMatrix));
    Out.vBinormal = vector(normalize(cross(Out.vNormal.xyz, Out.vTangent.xyz)), 0.f);
    Out.vTexcoord = In.vTexcoord;
    Out.vWorldPos = mul(vector(In.vPosition, 1.f), data.worldMatrix);
    Out.vProjPos = Out.vPosition;

    return Out;
}



struct PS_IN
{
    float4 vPosition : SV_POSITION;
    float4 vNormal : NORMAL;
    float4 vTangent : TANGENT;
    float4 vBinormal : BINORMAL;
    float2 vTexcoord : TEXCOORD0;
    float4 vWorldPos : TEXCOORD1;
    float4 vProjPos : TEXCOORD2;
};

struct PS_OUT
{
    vector vDiffuse : SV_TARGET0;
    vector vNormal : SV_TARGET1;
    vector vDepth : SV_TARGET2;
    vector vPickPos : SV_TARGET3;
};

struct PS_DIFFUSE_OUT
{
    vector vDiffuse : SV_TARGET0;
};

struct PS_NORMAL_OUT
{
    vector vDiffuse : SV_TARGET0;
    vector vNormal : SV_TARGET1;
};

PS_OUT PS_MAIN(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    vector vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);

    if (vMtrlDiffuse.a < 0.2f)
        discard;

    //vector vNormalDesc = g_NormalTexture.Sample(g_LinearSampler, In.vTexcoord);
    //float3 vNormal = vNormalDesc.xyz * 2.f - 1.f;
    //float3x3 WorldMatrix = float3x3(In.vTangent.xyz, In.vBinormal.xyz, In.vNormal.xyz);
    //vNormal = mul(vNormal, WorldMatrix);

    float4 blinkColor = COLOR_PALETTE[int(g_Attribute.w)];
    float blinkAlpha = g_Attribute.w - int(g_Attribute.w);

    Out.vDiffuse = lerp(vMtrlDiffuse, blinkColor, blinkAlpha);
    //Out.vNormal = vector(vNormal * 0.5f + 0.5f, 0.f);
    Out.vNormal = float4(In.vNormal.xyz * 0.5f + 0.5f, 0.f);
    Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / farZ, 0.f, 0.f);
    Out.vPickPos = vector(In.vWorldPos.xyz, asfloat(g_guid));

    return Out;
}

PS_OUT PS_MAIN_POINT(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    vector vMtrlDiffuse = g_DiffuseTexture.Sample(g_PointSampler, In.vTexcoord);

    if (vMtrlDiffuse.a < 0.2f)
        discard;

    float4 blinkColor = COLOR_PALETTE[int(g_Attribute.w)];
    float blinkAlpha = g_Attribute.w - int(g_Attribute.w);

    Out.vDiffuse = lerp(vMtrlDiffuse, blinkColor, blinkAlpha);
    Out.vNormal = float4(In.vNormal.xyz * 0.5f + 0.5f, 0.f);
    Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / farZ, 0.f, 0.f);
    Out.vPickPos = vector(In.vWorldPos.xyz, asfloat(g_guid));

    return Out;
}

PS_OUT PS_UpperTextureSeperation_MAIN(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;
    vector vMtrlDiffuse = (vector) 0;
    if (In.vNormal.y < 0.95f)
        vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);
    else
        vMtrlDiffuse = greenTexture.Sample(g_LinearSampler, In.vTexcoord);


    if (vMtrlDiffuse.a < 0.2f)
        discard;

    //vector vNormalDesc = g_NormalTexture.Sample(g_LinearSampler, In.vTexcoord);
    //float3 vNormal = vNormalDesc.xyz * 2.f - 1.f;
    //float3x3 WorldMatrix = float3x3(In.vTangent.xyz, In.vBinormal.xyz, In.vNormal.xyz);
    //vNormal = mul(vNormal, WorldMatrix);

    Out.vDiffuse = vMtrlDiffuse;
    //Out.vNormal = vector(vNormal * 0.5f + 0.5f, 0.f);
    Out.vNormal = float4(In.vNormal.xyz * 0.5f + 0.5f, 0.f);
    Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / farZ, 0.f, 0.f);
    Out.vPickPos = vector(In.vWorldPos.xyz, asfloat(g_guid));

    return Out;
}

PS_OUT PS_MaskingTerrainZweite_MAIN(PS_IN input)
{
    PS_OUT Out = (PS_OUT) 0;

    vector mask = maskingTexture.Sample(g_LinearSampler, input.vTexcoord);
    float2 texturePosition = input.vTexcoord * 100.0f;

    if (mask.r >= 0.7f)
        Out.vDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, input.vTexcoord);
    if (mask.g >= 0.9f)
        Out.vDiffuse = greenTexture.Sample(g_LinearSampler, texturePosition);
    else if (mask.b >= 0.9f)
        Out.vDiffuse = blueTexture.Sample(g_LinearSampler, texturePosition);
    else
    {
        Out.vDiffuse = greenTexture.Sample(g_LinearSampler, texturePosition);

        vector cyan = cyanTexture.Sample(g_LinearSampler, texturePosition);
        vector origin = g_DiffuseTexture.Sample(g_LinearSampler, input.vTexcoord);
        vector green = greenTexture.Sample(g_LinearSampler, texturePosition);

        float maxVal = max(max(mask.r, mask.g), max(mask.b, mask.a));
        float4 maskFinal = step(maxVal.xxxx, mask);

        Out.vDiffuse = maskFinal.r * origin + maskFinal.g * green + maskFinal.b * cyan + maskFinal.a * green;
    }


    if (Out.vDiffuse.a < 0.1f)
        discard;

    //vector vNormalDesc = g_NormalTexture.Sample(g_LinearSampler, input.vTexcoord);
    //float3 vNormal = vNormalDesc.xyz * 2.f - 1.f;
    //float3x3 WorldMatrix = float3x3(input.vTangent.xyz, input.vBinormal.xyz, input.vNormal.xyz);
    //
    //vNormal = mul(vNormal, WorldMatrix);
    //Out.vNormal = vector(vNormal * 0.5f + 0.5f, 0.f);
    //Out.vDepth = vector(input.vProjPos.z / input.vProjPos.w, input.vProjPos.w / farZ, 0.f, 0.f);
    //Out.vPickPos = vector(input.vWorldPos.xyz, asfloat(g_guid));

    Out.vNormal = float4(input.vNormal.xyz * 0.5f + 0.5f, 0.f);
    Out.vDepth = vector(input.vProjPos.z / input.vProjPos.w, input.vProjPos.w / farZ, 0.f, 0.f);
    Out.vPickPos = vector(input.vWorldPos.xyz, asfloat(g_guid));
    return Out;
}

PS_OUT PS_MaskingTerrain_MAIN(PS_IN input)
{
    PS_OUT Out = (PS_OUT) 0;

    vector mask = maskingTexture.Sample(g_LinearSampler, input.vTexcoord);
    float2 texturePosition = input.vTexcoord * 100.0f;

    if (mask.g >= 0.9f)
        Out.vDiffuse = greenTexture.Sample(g_LinearSampler, texturePosition);
    else if (mask.b >= 0.9f)
        Out.vDiffuse = blueTexture.Sample(g_LinearSampler, texturePosition);
    else
    {
        vector cyan = cyanTexture.Sample(g_LinearSampler, texturePosition);
        vector origin = g_DiffuseTexture.Sample(g_LinearSampler, input.vTexcoord);
        vector green = greenTexture.Sample(g_LinearSampler, texturePosition);

        float maxVal = max(max(mask.r, mask.g), max(mask.b, mask.a));
        float4 maskFinal = step(maxVal.xxxx, mask);

        Out.vDiffuse = maskFinal.r * origin + maskFinal.g * green + maskFinal.b * cyan + maskFinal.a * origin;
    }


    if (Out.vDiffuse.a < 0.1f)
        discard;

    //vector vNormalDesc = g_NormalTexture.Sample(g_LinearSampler, input.vTexcoord);
    //float3 vNormal = vNormalDesc.xyz * 2.f - 1.f;
    //float3x3 WorldMatrix = float3x3(input.vTangent.xyz, input.vBinormal.xyz, input.vNormal.xyz);
    //
    //vNormal = mul(vNormal, WorldMatrix);
    //Out.vNormal = vector(vNormal * 0.5f + 0.5f, 0.f);
    //Out.vDepth = vector(input.vProjPos.z / input.vProjPos.w, input.vProjPos.w / farZ, 0.f, 0.f);
    //Out.vPickPos = vector(input.vWorldPos.xyz, asfloat(g_guid));

    Out.vNormal = float4(input.vNormal.xyz * 0.5f + 0.5f, 0.f);
    Out.vDepth = vector(input.vProjPos.z / input.vProjPos.w, input.vProjPos.w / farZ, 0.f, 0.f);
    Out.vPickPos = vector(input.vWorldPos.xyz, asfloat(g_guid));
    return Out;
}
float4 BlendToWhite(float4 baseColor, float factor)
{
    // clamp to [0,1] to ensure safety

    factor = step(g_fWaterEdge, saturate(factor)); // same as clamp(factor, 0.0, 1.0)

    float4 white = float4(1.0, 1.0, 1.0, 0.96f); // same alpha as base

    return lerp(baseColor, white, factor);
}

PS_NORMAL_OUT PS_FlowingNormal_MAIN(PS_IN In)
{
    PS_NORMAL_OUT Out = (PS_NORMAL_OUT) 0;
    float2 infoTex = float2((In.vProjPos.x / In.vProjPos.w) * 0.5f + 0.5f, (In.vProjPos.y / In.vProjPos.w) * -0.5f + 0.5f);
    vector depthInfomation = g_DepthTexture.Sample(g_LinearSampler, infoTex);
    //Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / farZ, 0.f, 0.f);

    vector vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);
    float2 borderTextureCoordination = float2(1.0f - saturate((depthInfomation.y * farZ - In.vProjPos.w) * 2.0f), In.vTexcoord.y);

    if (vMtrlDiffuse.a < 0.1f)
        discard;

    // if (borderTextureCoordination.x != 0.0f) BlendToWhite가 안될수록 투명도를 맥이기
    vMtrlDiffuse.a = g_fWaterAlpha;
    vMtrlDiffuse = BlendToWhite(vMtrlDiffuse, borderTextureCoordination.x);

    float2 streamingTextureCoordination = In.vTexcoord;
    streamingTextureCoordination.y += outerValue1;

    vector vNormalDesc = g_NormalTexture.Sample(g_LinearSampler, streamingTextureCoordination);
    float3 vNormal = vNormalDesc.xyz * 2.f - 1.f;
    float3x3 WorldMatrix = float3x3(In.vTangent.xyz, In.vBinormal.xyz, In.vNormal.xyz);

    vNormal = mul(vNormal, WorldMatrix);

    Out.vDiffuse = vMtrlDiffuse;
    Out.vNormal = vector(vNormal * 0.5f + 0.5f, 0.f);
    //Out.vPickPos = vector(In.vWorldPos.xyz, asfloat(g_guid));

    return Out;
}
float getRadiusValue(float x, float y)
{
    float radius = 0.8f;
    float k = 15.0f; // 커질수록 경계가 더 날카로움
    float distance = sqrt(x * x + y * y);

    if (distance <= radius)
        return 1.0f;
    else
        return exp(-k * (distance - radius));
}

PS_OUT PS_Tree_MAIN(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    float maxIntervalDistance = 1.0f;
    float distance = In.vProjPos.w - abs(cameraDistance);
    //if (In.vProjPos.w < abs(cameraDistance) + maxIntervalDistance)
    if (distance < maxIntervalDistance)
    {
        if (dither4x4(int2(In.vPosition.xy)) < getRadiusValue(In.vProjPos.x / In.vProjPos.w, In.vProjPos.y / In.vProjPos.w) - saturate(distance / maxIntervalDistance))
            discard;
        //float distanceValue = saturate(distance / maxIntervalDistance);
        //float dithered = dither4x4(int2(In.vPosition.xy));
        //float transparent = getValue(In.vProjPos.x / In.vProjPos.w, In.vProjPos.y / In.vProjPos.w);
        //if (dithered < transparent - distanceValue)
        //    discard;
    }



    vector vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);


    if (vMtrlDiffuse.a < 0.1f)
        discard;

    if (vMtrlDiffuse.r > 0.9f && vMtrlDiffuse.g > 0.9f && vMtrlDiffuse.b > 0.9f)
        Out.vDiffuse = greenTexture.Sample(g_LinearSampler, In.vTexcoord);
    else
        Out.vDiffuse = vMtrlDiffuse;

    //vector vNormalDesc = g_NormalTexture.Sample(g_LinearSampler, In.vTexcoord);
    //float3 vNormal = vNormalDesc.xyz * 2.f - 1.f;
    //float3x3 WorldMatrix = float3x3(In.vTangent.xyz, In.vBinormal.xyz, In.vNormal.xyz);
    //vNormal = mul(vNormal, WorldMatrix);

    //Out.vNormal = vector(vNormal * 0.5f + 0.5f, 0.f);
    Out.vNormal = float4(In.vNormal.xyz * 0.5f + 0.5f, 0.f);
    Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / farZ, 0.f, 0.f);
    Out.vPickPos = vector(In.vWorldPos.xyz, asfloat(g_guid));

    return Out;
}

PS_OUT PS_Bush_MAIN(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;


    vector vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);


    if (vMtrlDiffuse.a < 0.1f)
        discard;

    if (vMtrlDiffuse.r > 0.9f && vMtrlDiffuse.g > 0.9f && vMtrlDiffuse.b > 0.9f)
        Out.vDiffuse = greenTexture.Sample(g_LinearSampler, In.vTexcoord);
    else
        Out.vDiffuse = vMtrlDiffuse;

    //vector vNormalDesc = g_NormalTexture.Sample(g_LinearSampler, In.vTexcoord);
    //float3 vNormal = vNormalDesc.xyz * 2.f - 1.f;
    //float3x3 WorldMatrix = float3x3(In.vTangent.xyz, In.vBinormal.xyz, In.vNormal.xyz);
    //vNormal = mul(vNormal, WorldMatrix);

    //Out.vNormal = vector(vNormal * 0.5f + 0.5f, 0.f);
    Out.vNormal = float4(In.vNormal.xyz * 0.5f + 0.5f, 0.f);
    Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / farZ, 0.f, 0.f);
    Out.vPickPos = vector(In.vWorldPos.xyz, asfloat(g_guid));

    return Out;
}

PS_OUT PS_Grass_MAIN(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    vector vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);


    if (vMtrlDiffuse.a < 0.1f)
        discard;
    //vMtrlDiffuse.xyz *= 0.98f * In.vNormal.y;
    vMtrlDiffuse.xyz *= pow(In.vNormal.y, 4.0f) - 0.05f;

    Out.vDiffuse = vMtrlDiffuse;
    Out.vNormal = float4(In.vNormal.xyz * 0.5f + 0.5f, 0.f);
    Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / farZ, 0.f, 0.f);
    Out.vPickPos = vector(In.vWorldPos.xyz, asfloat(g_guid));

    return Out;
}

PS_DIFFUSE_OUT PS_SKILLINDICATOR(PS_IN In)
{
    PS_DIFFUSE_OUT Out = (PS_DIFFUSE_OUT) 0;

    vector vDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);
    float4 depth = g_DepthTexture.Sample(g_LinearClampSampler, In.vTexcoord); // Depth
    float fViewZ = depth.y * 500.f;

    vector vWorldPos = In.vWorldPos;

    // === 크로스 격자 패턴 계산 ===
    float2 tiling = float2(8.0, 8.0);
    float radius = 0.25;

    float2 pos = vWorldPos.xz * tiling;

    float row = floor(pos.y);
    float xOffset = fmod(row, 2.0) * 0.5; // 교차 배치용 X 오프셋

    float2 posOffset = float2(pos.x + xOffset, pos.y);
    float2 local = frac(posOffset);
    float2 delta = local - 0.5;
    float dist = length(delta);
    float inside = step(dist, radius);

    float4 darkColor = vDiffuse * 0.5f;

    // y좌표가 0.5까지만 올라가므로, 그에 대한 값
    float offset = (1 - In.vTexcoord.y) * 2.0f;
    float noramlTime = g_MaskValue.y;
    float useHighlight = step(offset, noramlTime);
    float4 focusColor = vDiffuse * 0.5f;
    focusColor.r = lerp(0.5f, 1.0f, useHighlight);

    Out.vDiffuse = lerp(darkColor, focusColor, inside);

    return Out;
}

struct PS_OUT_SHADOW
{
    float4 vLightDepth : SV_TARGET0;
};

PS_OUT_SHADOW PS_MAIN_LIGHTDEPTH(PS_IN In)
{
    PS_OUT_SHADOW Out = (PS_OUT_SHADOW) 0;

    float ndcZ = In.vProjPos.z / In.vProjPos.w;
    float perspectivedDepth = In.vProjPos.w / 500.f; // 픽셀의 원래 거리를 복구할 때 사용
    Out.vLightDepth = vector(ndcZ, perspectivedDepth, 0.f, 0);
    return Out;
}

struct PS_OUT_OUTLINE
{
    float4 vColor : SV_TARGET0;
};

VS_OUT VS_OUTLINE(VS_IN In)
{
    VS_OUT Out = (VS_OUT) 0;

    matrix matWV, matWVP;
    matWV  = mul(g_WorldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    float outlineThickness = g_Attribute.y;

    // 버텍스를 클립 공간으로 변환
    float4 clipPos = mul(vector(In.vPosition, 1.f), matWVP);

    // 노멀을 클립 공간 방향으로 변환 (w=0: 방향 벡터)
    float4 normalClip = mul(vector(In.vNormal, 0.f), matWVP);

    // NDC에서 2D 정규화 후 종횡비 보정
    // NDC x 1단위 = 화면 너비/2 픽셀, y 1단위 = 화면 높이/2 픽셀 → 픽셀 기준 등폭을 위해 보정
    // g_ProjMatrix._11 / _22 == 1 / aspectRatio
    float2 normalNDC = normalize(normalClip.xy);
    normalNDC.x *= g_ProjMatrix._11 / g_ProjMatrix._22;

    // 클립 공간에서 돌출 (w를 곱해 NDC 오프셋 → 클립 오프셋으로 역변환)
    // 이로써 거리에 무관하게 스크린 픽셀 두께가 일정해짐
    clipPos.xy += normalNDC * outlineThickness * clipPos.w;

    Out.vPosition = clipPos;
    Out.vNormal   = normalize(mul(vector(In.vNormal,   0.f), g_WorldMatrix));
    Out.vTangent  = normalize(mul(vector(In.vTangent,  0.f), g_WorldMatrix));
    Out.vBinormal = vector(normalize(cross(Out.vNormal.xyz, Out.vTangent.xyz)), 0.f);
    Out.vTexcoord = In.vTexcoord;
    Out.vWorldPos = mul(vector(In.vPosition, 1.f), g_WorldMatrix);
    Out.vProjPos  = clipPos;

    return Out;
}

PS_OUT_OUTLINE PS_OUTLINE(PS_IN In)
{
    PS_OUT_OUTLINE Out = (PS_OUT_OUTLINE) 0;

    int outlineColorIndex = round(g_Attribute.z);
    Out.vColor = COLOR_PALETTE[outlineColorIndex];

    return Out;
}

technique11 DefaultTechnique
{
    pass Default
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }
    pass TerrainPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MaskingTerrain_MAIN();
    }
    pass FlowingNormalPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_NoWrite, 0);
        SetBlendState(BS_AlphaBlend, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_FlowingNormal_MAIN();
    }

    pass DefaultInstancedMesh
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        SetComputeShader(CompileShader(cs_5_0, CS_AABBtoFrustumDepth_Main()));
        VertexShader = compile vs_5_0 VS_Instanced_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }
    pass UpperTextureSeperationInstancedMesh
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        SetComputeShader(CompileShader(cs_5_0, CS_AABBtoFrustumDepth_Main()));
        VertexShader = compile vs_5_0 VS_Instanced_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_UpperTextureSeperation_MAIN();
    }
    pass TerrainZweitePass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MaskingTerrainZweite_MAIN();
    }
    //pass InstancedMeshDistanceCull // CS_DistanceCalculate_Main
    //{
    //    SetRasterizerState(RS_Default);
    //    SetDepthStencilState(DSS_Default, 0);
    //    SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
    //
    //    SetComputeShader(CompileShader(cs_5_0, CS_DistanceCalculate_Main()));
    //    VertexShader = compile vs_5_0 VS_Instanced_MAIN();
    //    GeometryShader = NULL;
    //    PixelShader = compile ps_5_0 PS_MAIN();
    //}
    pass Trees
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        SetComputeShader(CompileShader(cs_5_0, CS_AABBtoFrustumDepth_Main()));
        VertexShader = compile vs_5_0 VS_Instanced_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Tree_MAIN();
    }

    pass Bushes
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        SetComputeShader(CompileShader(cs_5_0, CS_AABBtoFrustumDepth_Main()));
        VertexShader = compile vs_5_0 VS_Instanced_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Bush_MAIN();
    }

    pass SkillIndicator
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Draw_Priority, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_SKILLINDICATOR();
    }

    pass Grass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        SetComputeShader(CompileShader(cs_5_0, CS_DistanceCalculate_Main()));
        VertexShader = compile vs_5_0 VS_Instanced_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Grass_MAIN();
    }

    pass LightDepth
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN_LIGHTDEPTH();
    }

    pass LightDepth_InstancedModel
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_Instanced_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN_LIGHTDEPTH();
    }

    pass TreeTwo
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        SetComputeShader(CompileShader(cs_5_0, CS_AABBtoFrustumDepth_Main()));
        VertexShader = compile vs_5_0 VS_Instanced_MAIN_Second();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Tree_MAIN();
    }

    pass BushesTwo
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        SetComputeShader(CompileShader(cs_5_0, CS_AABBtoFrustumDepth_Main()));
        VertexShader = compile vs_5_0 VS_Instanced_MAIN_Second();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Bush_MAIN();
    }

    pass Outline
    {
        SetRasterizerState(RS_Outline);
        SetDepthStencilState(DSS_NoWrite, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_OUTLINE();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_OUTLINE();
    }

    pass Draw_PointSample
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN_POINT();
    }

    pass Flower
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        SetComputeShader(CompileShader(cs_5_0, CS_DistanceCalculate_Main()));
        VertexShader = compile vs_5_0 VS_Instanced_LessShade_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_Grass_MAIN();
    }

}
