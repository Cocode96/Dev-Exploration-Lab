#include "Engine_Shader_Defines.hlsli"

matrix      g_WorldMatrix, g_ViewMatrix, g_ProjMatrix;
matrix      g_BoneMatrices[512]; /* 메시에게 영향을 주는 뼈 배열 */
StructuredBuffer<float3> g_ShapeKey : register(t5);
float g_ShapeKeyValue;
uint        g_guid;

Texture2D<float4> g_DiffuseTexture;
Texture2D<float4> g_LerpTexture;
float g_LerpValue;

float2 g_fTexOffset;
float2 g_fTexScale;
matrix g_MouthOffsetMatrix;

// 옷이 피부를 뚫는 경우를 해결하기 위함
float g_ClothOffset;

float4 g_vColorR;
float4 g_vColorG;
float4 g_vColorB;
float4 g_vColorM;

Texture2D<float4> g_MaterialTexture;
float4 g_MaterialValue = { 0,0,0,0 }; // { emissive , , ,}
// - emissive : 1이면 블룸 적용, 쉐도우 안먹기
float4 g_Attribute; // { transparent, outline thickness, outline kind , 미정 }
// - transparent : 0~1 투명도를 나타냄. 1이면 투명
// - outline thickness : 외곽선 두께. 별도의 색상이 필요할 수 있으므로 여기서 없어질 수 있음
// - outline kind : 외곽선 종류. 이거에 따라서 어떤 색상을 사용할지 결정
// - (후보) Specular 값을 지정하는 Roughness/Metalic
// - (후보) 데미지를 입었을 시, 하얗게 번쩍이는 Blink 효과
// - Metalic 의 경우, 재질에 언제나 적용되어야하는 값이므로 제외할 가능성이 큼.

// 디졸브
texture2D g_NoiseTexture;
float g_fDissolveRatio;
float g_fDissolveEdgeWidth;
float4 g_vDissolveColor;

struct VS_IN
{
    float3 vPosition : POSITION;
    float3 vNormal : NORMAL;
    float2 vTexcoord : TEXCOORD0;
    float3 vTangent : TANGENT;

    uint4  vBlendIndex : BLENDINDEX;
    float4 vBlendWeight : BLENDWEIGHT;
    uint iVertexIndex : VERTEXINDEX;
};

struct VS_OUT
{
    float4 vPosition : SV_POSITION;
    float4 vNormal : NORMAL;
    float2 vTexcoord : TEXCOORD0;
    float4 vWorldPos : TEXCOORD1;
    float4 vProjPos : TEXCOORD2;
};

// 리턴값 VS_MAIN(float3 vPosition : POSITION, float2 vTexcoord : TEXCOORD0)
VS_OUT VS_MAIN(VS_IN In)
{
    /* 기타 변환들을 수행한다.*/
    VS_OUT Out = (VS_OUT)0;

    float fWeightW = 1.f - (In.vBlendWeight.x + In.vBlendWeight.y + In.vBlendWeight.z);

    matrix BoneMatrix = g_BoneMatrices[In.vBlendIndex.x] * In.vBlendWeight.x +
        g_BoneMatrices[In.vBlendIndex.y] * In.vBlendWeight.y +
        g_BoneMatrices[In.vBlendIndex.z] * In.vBlendWeight.z +
        g_BoneMatrices[In.vBlendIndex.w] * fWeightW;

    vector vPosition = vector(In.vPosition, 1.f);
    vPosition.xyz += g_ShapeKey[In.iVertexIndex] * g_ShapeKeyValue;
    vPosition = mul(vPosition, BoneMatrix);
    vector vNormal = mul(vector(In.vNormal, 0.f), BoneMatrix);

    matrix matWV, matWVP;

    matWV = mul(g_WorldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    float4 position = mul(vPosition, matWVP);

    // Normal은 World Matrix의 역전치로 변환 (비균등 스케일 대응)
    // HLSL에 inverse()가 없으므로 adjugate(= cofactor행렬) 사용; normalize 이후 /det 불필요
    float3x3 W = (float3x3)g_WorldMatrix;
    float3x3 normalMat = float3x3(cross(W[1], W[2]), cross(W[2], W[0]), cross(W[0], W[1]));
    Out.vPosition = position;
    Out.vNormal = normalize(float4(mul(vNormal.xyz, normalMat), 0.f));
    Out.vTexcoord = In.vTexcoord;
    Out.vWorldPos = mul(vPosition, g_WorldMatrix);
    Out.vProjPos = Out.vPosition;

    return Out;
}

VS_OUT VS_CLOTH(VS_IN In)
{
    /* 기타 변환들을 수행한다.*/
    VS_OUT Out = (VS_OUT) 0;

    float fWeightW = 1.f - (In.vBlendWeight.x + In.vBlendWeight.y + In.vBlendWeight.z);

    matrix BoneMatrix = g_BoneMatrices[In.vBlendIndex.x] * In.vBlendWeight.x +
        g_BoneMatrices[In.vBlendIndex.y] * In.vBlendWeight.y +
        g_BoneMatrices[In.vBlendIndex.z] * In.vBlendWeight.z +
        g_BoneMatrices[In.vBlendIndex.w] * fWeightW;

    vector vPosition = vector(In.vPosition, 1.f);
    vPosition.xyz += g_ShapeKey[In.iVertexIndex] * g_ShapeKeyValue;
    vPosition = mul(vPosition, BoneMatrix);
    vector vNormal = mul(vector(In.vNormal, 0.f), BoneMatrix);
    vPosition.xyz += vNormal.xyz * g_ClothOffset;

    matrix matWV, matWVP;

    matWV = mul(g_WorldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    float3x3 W = (float3x3)g_WorldMatrix;
    float3x3 normalMat = float3x3(cross(W[1], W[2]), cross(W[2], W[0]), cross(W[0], W[1]));
    Out.vPosition = mul(vPosition, matWVP);
    Out.vNormal = normalize(float4(mul(vNormal.xyz, normalMat), 0.f));
    Out.vTexcoord = In.vTexcoord;
    Out.vWorldPos = mul(vPosition, g_WorldMatrix);
    Out.vProjPos = Out.vPosition;

    return Out;
}

VS_OUT VS_TEXOFFSET(VS_IN In)
{
    /* 기타 변환들을 수행한다.*/
    VS_OUT Out = (VS_OUT)0;

    float fWeightW = 1.f - (In.vBlendWeight.x + In.vBlendWeight.y + In.vBlendWeight.z);

    matrix BoneMatrix = g_BoneMatrices[In.vBlendIndex.x] * In.vBlendWeight.x +
        g_BoneMatrices[In.vBlendIndex.y] * In.vBlendWeight.y +
        g_BoneMatrices[In.vBlendIndex.z] * In.vBlendWeight.z +
        g_BoneMatrices[In.vBlendIndex.w] * fWeightW;

    vector vPosition = mul(vector(In.vPosition, 1.f), g_MouthOffsetMatrix );
    vPosition = mul(vPosition, BoneMatrix);
    vector vNormal = mul(vector(In.vNormal, 0.f), g_MouthOffsetMatrix);
    vNormal = mul(vNormal, BoneMatrix);

    matrix matWV, matWVP;

    matWV = mul(g_WorldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    Out.vPosition = mul(vPosition, matWVP);
    Out.vNormal = normalize(mul(vNormal, g_WorldMatrix));

    float2 scaledUV = lerp(float2(0.5f, 0.5f), In.vTexcoord, 1.4f);
    Out.vTexcoord = scaledUV * g_fTexScale + g_fTexOffset;
    Out.vWorldPos = mul(vPosition, g_WorldMatrix);
    Out.vProjPos = Out.vPosition;

    return Out;
}

VS_OUT VS_OUTLINE(VS_IN In)
{
    /* 기타 변환들을 수행한다.*/
    VS_OUT Out = (VS_OUT) 0;

    float fWeightW = 1.f - (In.vBlendWeight.x + In.vBlendWeight.y + In.vBlendWeight.z);

    matrix BoneMatrix = g_BoneMatrices[In.vBlendIndex.x] * In.vBlendWeight.x +
        g_BoneMatrices[In.vBlendIndex.y] * In.vBlendWeight.y +
        g_BoneMatrices[In.vBlendIndex.z] * In.vBlendWeight.z +
        g_BoneMatrices[In.vBlendIndex.w] * fWeightW;

    vector vPosition = vector(In.vPosition, 1.f);
    vPosition.xyz += g_ShapeKey[In.iVertexIndex] * g_ShapeKeyValue;
    vPosition = mul(vPosition, BoneMatrix);
    vector vNormal = mul(vector(In.vNormal, 0.f), BoneMatrix);

    float outlineThickness = g_Attribute.y;
    vPosition.xyz += vNormal.xyz * outlineThickness;

    matrix matWV, matWVP;

    matWV = mul(g_WorldMatrix, g_ViewMatrix);
    matWVP = mul(matWV, g_ProjMatrix);

    float4 position = mul(vPosition, matWVP);

    float3x3 W = (float3x3)g_WorldMatrix;
    float3x3 normalMat = float3x3(cross(W[1], W[2]), cross(W[2], W[0]), cross(W[0], W[1]));
    Out.vPosition = position;
    Out.vNormal = normalize(float4(mul(vNormal.xyz, normalMat), 0.f));
    Out.vTexcoord = In.vTexcoord;
    Out.vWorldPos = mul(vPosition, g_WorldMatrix);
    Out.vProjPos = Out.vPosition;

    return Out;
}

struct PS_IN
{
    float4 vPosition : SV_POSITION;
    float4 vNormal : NORMAL;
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

float dither4x4(int2 pos)
{
    int x = pos.x & 3; // %4와 같음, 0000 0011 과 비트연산
    int y = pos.y & 3;

    // 4x4 Bayer Matrix normalized [0, 1)
    float thresholdMatrix[16] =
    {
        0.0 / 16, 8.0 / 16, 2.0 / 16, 10.0 / 16,
        12.0 / 16, 4.0 / 16, 14.0 / 16, 6.0 / 16,
        3.0 / 16, 11.0 / 16, 1.0 / 16, 9.0 / 16,
        15.0 / 16, 7.0 / 16, 13.0 / 16, 5.0 / 16
    };

    return thresholdMatrix[y * 4 + x];
}

PS_OUT PS_MAIN(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    vector vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);
    int2 screen = int2(In.vPosition.xy);
    float dithered = dither4x4(screen);
    float transparent = g_Attribute.x;
    if (dithered < transparent)
        discard;
    if (vMtrlDiffuse.a < 0.1f)
        discard;

    float4 blinkColor = COLOR_PALETTE[int(g_Attribute.w)];
    float blinkAlpha = g_Attribute.w - int(g_Attribute.w);

    Out.vDiffuse = lerp(vMtrlDiffuse, blinkColor, blinkAlpha);
    Out.vNormal = vector(In.vNormal.xyz * 0.5f + 0.5f, 0.f);
    float rimAlpha = 1.0f; // 뜬금없지만 여기에 림라이트를 킬지 말지 여부를 좀 넣어둠
    float emissive = g_MaterialValue.x;
    Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / 500.f, emissive, rimAlpha);
    Out.vPickPos = vector(In.vWorldPos.xyz, asfloat(g_guid));

    return Out;
}

PS_OUT PS_DYE(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    vector vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);
    int2 screen = int2(In.vPosition.xy);
    float dithered = dither4x4(screen);
    float transparent = g_Attribute.x;
    if (dithered < transparent)
        discard;


    float3 diffuse = float3(0,0,0);

    static const float brightnessLUT[4] = { 1.1f, 1.0f, 0.5f, 0.0f };
    static const float bucketBounds[3] = { 0.1f, 0.22f, 0.48f };

    static const float BUCKET_WIDTH = 0.08f;
    static const float MAX_CUT = 0.5f;
    // 값들은 0, 31/255(0.121), 63/255(0.242) 정도를 상정함. 0.5를 넘어서면 다른 컬러파츠로 인식
    int r = 0, g = 0, b = 0;
    r += step(bucketBounds[0], vMtrlDiffuse.r);
    r += step(bucketBounds[1], vMtrlDiffuse.r);
    r += step(bucketBounds[2], vMtrlDiffuse.r);

    g += step(bucketBounds[0], vMtrlDiffuse.g);
    g += step(bucketBounds[1], vMtrlDiffuse.g);
    g += step(bucketBounds[2], vMtrlDiffuse.g);

    b += step(bucketBounds[0], vMtrlDiffuse.b);
    b += step(bucketBounds[1], vMtrlDiffuse.b);
    b += step(bucketBounds[2], vMtrlDiffuse.b);

    diffuse += brightnessLUT[r] * g_vColorR;
    diffuse += brightnessLUT[g] * g_vColorG;
    diffuse += brightnessLUT[b] * g_vColorB;
    diffuse += max(vMtrlDiffuse.r - 0.5f, 0) * 2.0f * g_vColorM; // 특정 값이 1이라면, 염색으로 변하는 값이 아닌 장갑의 금속부분마냥 특이한 피스임

    diffuse = saturate(diffuse);

    float4 blinkColor = COLOR_PALETTE[int(g_Attribute.w)];
    float blinkAlpha = g_Attribute.w - int(g_Attribute.w);
    diffuse = lerp(diffuse, blinkColor.xyz, blinkAlpha);

    Out.vDiffuse = float4(diffuse, 1.0f);
    Out.vNormal = vector(In.vNormal.xyz * 0.5f + 0.5f, 0.f);
    float rimAlpha = 1.0f;
    Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / 500.f, 0.f, rimAlpha);
    Out.vPickPos = vector(In.vWorldPos.xyz, asfloat(g_guid));

    return Out;
}


PS_OUT PS_MAIN_NONPICKED(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    vector vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);

    if (vMtrlDiffuse.a < 0.3f)
        discard;

    Out.vDiffuse = vMtrlDiffuse;
    Out.vNormal = vector(In.vNormal.xyz * 0.5f + 0.5f, 0.f);
    Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / 500.f, 0.f, 0.f);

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

PS_OUT_OUTLINE PS_OUTLINE(PS_IN In)
{
    PS_OUT_OUTLINE Out = (PS_OUT_OUTLINE) 0;

    int outlineColorIndex = round(g_Attribute.z);
    Out.vColor = COLOR_PALETTE[outlineColorIndex];

    return Out;
}

PS_OUT PS_DISSOLVE(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    // 디졸브 마스크용 노이즈 샘플링
    float noise = g_NoiseTexture.Sample(g_LinearSampler, In.vTexcoord).r;
    float4 vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);

    // 디졸브 처리
    if (noise < g_fDissolveRatio)
    {
        // 디졸브 엣지 강조 (선택 사항)
        if ((g_fDissolveRatio - noise) < g_fDissolveEdgeWidth)
            Out.vDiffuse = g_vDissolveColor * (1.f - g_fDissolveRatio);
        else
            discard;
    }
    else
    {
        Out.vDiffuse = vMtrlDiffuse * (1.f - g_fDissolveRatio);
    }

    // 간단한 Normal, Depth 출력 (정석적으로 G-buffer에 값이 들어가야 한다면)
    Out.vNormal = vector(In.vNormal.xyz * 0.5f + 0.5f, 0.f);
    Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / 500.f, 0.f, 0.f);

    return Out;
}


PS_OUT PS_LERP(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    vector vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);
    vector vLerpDiffuse = g_LerpTexture.Sample(g_LinearSampler, In.vTexcoord);

    vector vTexture = lerp(vMtrlDiffuse, vLerpDiffuse, g_LerpValue);

    int2 screen = int2(In.vPosition.xy);
    float dithered = dither4x4(screen);
    float transparent = g_Attribute.x;
    if (dithered < transparent)
        discard;
    if (vTexture.a < 0.1f)
        discard;

    float4 blinkColor = COLOR_PALETTE[int(g_Attribute.w)];
    float blinkAlpha = g_Attribute.w - int(g_Attribute.w);

    Out.vDiffuse = lerp(vTexture, blinkColor, blinkAlpha);
    Out.vNormal = vector(In.vNormal.xyz * 0.5f + 0.5f, 0.f);
    float rimAlpha = 1.0f; // 뜬금없지만 여기에 림라이트를 킬지 말지 여부를 좀 넣어둠
    float emissive = g_MaterialValue.x;
    Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / 500.f, emissive, rimAlpha);
    Out.vPickPos = vector(In.vWorldPos.xyz, asfloat(g_guid));

    return Out;
}

PS_OUT PS_MATTEX(PS_IN In)
{
    PS_OUT Out = (PS_OUT) 0;

    vector vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord);
    vector vMtrlTexture = g_MaterialTexture.Sample(g_LinearSampler, In.vTexcoord);
    int2 screen = int2(In.vPosition.xy);
    float dithered = dither4x4(screen);
    float transparent = g_Attribute.x;
        if (dithered < transparent)
            discard;
        if (vMtrlDiffuse.a < 0.1f)
            discard;

    float4 blinkColor = COLOR_PALETTE[int(g_Attribute.w)];
    float blinkAlpha = g_Attribute.w - int(g_Attribute.w);

    Out.vDiffuse = lerp(vMtrlDiffuse, blinkColor, blinkAlpha);
    Out.vNormal = vector(In.vNormal.xyz * 0.5f + 0.5f, 0.f);
    float rimAlpha = 1.0f; // 뜬금없지만 여기에 림라이트를 킬지 말지 여부를 좀 넣어둠
    float emissive = vMtrlTexture.x * g_MaterialValue.x;
    Out.vDepth = vector(In.vProjPos.z / In.vProjPos.w, In.vProjPos.w / 500.f, emissive, rimAlpha);
    Out.vPickPos = vector(In.vWorldPos.xyz, asfloat(g_guid));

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

    pass NonPicked
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN_NONPICKED();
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

    pass Outline
    {
        SetRasterizerState(RS_Outline);
        SetDepthStencilState(DSS_NoWrite, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_OUTLINE();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_OUTLINE();
    }

    pass Mouth
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_TEXOFFSET();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }

    pass DyePass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_DYE();
    }

    pass Cloth
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_CLOTH();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_DYE();
    }

    pass DissolvePass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);

        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_DISSOLVE();
    }

    pass LerpPass
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_LERP();
    }

    pass NormalOffset
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_CLOTH();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MAIN();
    }

    pass MaterialTexture
    {
        SetRasterizerState(RS_Default);
        SetDepthStencilState(DSS_Default, 0);
        SetBlendState(BS_Default, float4(0.f, 0.f, 0.f, 0.f), 0xffffffff);
        VertexShader = compile vs_5_0 VS_MAIN();
        GeometryShader = NULL;
        PixelShader = compile ps_5_0 PS_MATTEX();
    }

}
