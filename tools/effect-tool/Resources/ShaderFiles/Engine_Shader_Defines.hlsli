// ================ Color ====================
// Engine_Enum.h 와 항상 일치하도록 주의
static const float4 COLOR_BLACK = { 0.0f, 0.0f, 0.0f, 1.0f }; // BLACK
static const float4 COLOR_WHITE = { 1.0f, 1.0f, 1.0f, 1.0f }; // WHITE
static const float4 COLOR_RED = { 1.0f, 0.0f, 0.0f, 1.0f }; // RED
static const float4 COLOR_GREEN = { 0.0f, 1.0f, 0.0f, 1.0f }; // GREEN
static const float4 COLOR_BLUE = { 0.0f, 0.0f, 1.0f, 1.0f }; // BLUE
static const float4 COLOR_FRIENDLY = { 0.710f, 0.902f, 0.114f, 1.0f }; // FRIENDLY
static const float4 COLOR_DARK_RED = { 0.533f, 0.0f, 0.082f, 1.0f }; // DARK_RED
static const float4 COLOR_COBALT_BLUE = { 0.0f, 0.278f, 0.671f, 1.0f }; // COBALT_BLUE
static const float4 COLOR_SKY_BLUE = { 0.643f, 0.867f, 0.925f, 1.0f }; // SKY_BLUE
static const float4 COLOR_LIGHT_BLUE = { 0.6078f, 0.9607f, 1.0f, 1.0f }; // LIGHT_BLUE

static const float4 COLOR_PALETTE[] =
{
    COLOR_BLACK
    , COLOR_WHITE
    , COLOR_RED
    , COLOR_GREEN
    , COLOR_BLUE
    , COLOR_FRIENDLY
    , COLOR_DARK_RED
    , COLOR_COBALT_BLUE
    , COLOR_SKY_BLUE
    , COLOR_LIGHT_BLUE
};

// =========== Sampler ===================

sampler g_LinearSampler = sampler_state
{
    Filter = MIN_MAG_MIP_LINEAR;
    AddressU = WRAP;
    AddressV = WRAP;
};

sampler g_PointSampler = sampler_state
{
    Filter = MIN_MAG_MIP_POINT;
    AddressU = WRAP;
    AddressV = WRAP;
};

sampler g_PointSampler_BORDER = sampler_state
{
    Filter = MIN_MAG_MIP_POINT;
    AddressU = BORDER; // ← WRAP → BORDER
    AddressV = BORDER; // ← WRAP → BORDER
    BorderColor = float4(0, 0, 0, 0); // 검은색
};

sampler g_PointSampler_clamp = sampler_state
{
    Filter = MIN_MAG_MIP_POINT;
    AddressU = CLAMP;
    AddressV = CLAMP;
};

sampler g_LinearClampSampler = sampler_state
{
    Filter = MIN_MAG_MIP_LINEAR;
    AddressU = CLAMP;
    AddressV = CLAMP;
};

sampler g_PointClampSampler = sampler_state
{
    Filter = MIN_MAG_MIP_POINT;
    AddressU = CLAMP;
    AddressV = CLAMP;
};

sampler g_BorderOneSampler = sampler_state
{
    Filter = MIN_MAG_MIP_LINEAR;
    AddressU = BORDER;
    AddressV = BORDER;
    BorderColor = float4(1, 1, 1, 1); // ONE
};

//D3D11_RASTERIZER_DESC
RasterizerState RS_Default
{
    FillMode = Solid;
    CullMode = Back;
    FrontCounterClockwise = FALSE;
};

RasterizerState RS_Wireframe
{
    FillMode = Wireframe;
    CullMode = Back;
    FrontCounterClockwise = FALSE;
};

RasterizerState RS_Cull_None
{
    FillMode = Solid;
    CullMode = NONE;
    FrontCounterClockwise = FALSE;
};

RasterizerState RS_Outline
{
    FillMode = Solid;
    CullMode = NONE;
    FrontCounterClockwise = FALSE;
};

DepthStencilState DSS_Default
{
    DepthEnable = true;
    DepthWriteMask = all;
    DepthFunc = less_equal;
};

DepthStencilState DSS_Draw_Priority
{
    DepthEnable = false;
    DepthWriteMask = zero;
};

DepthStencilState DSS_NoWrite
{
    DepthEnable = true;
    DepthWriteMask = zero;
    DepthFunc = less_equal;
};

BlendState BS_Default
{
    BlendEnable[0] = false;
};

BlendState BS_AlphaBlend
{
    BlendEnable[0] = true;

    SrcBlend = Src_Alpha;
    DestBlend = Inv_Src_Alpha;
    BlendOp = Add;
};

BlendState BS_One
{
    BlendEnable[0] = true;
    BlendEnable[1] = true;
    SrcBlend = One;
    DestBlend = One;
    BlendOp = Add;
};

// 아래부터 추가 된 것 (로직 정리는 필요)

sampler g_AnisoSampler = sampler_state
{
    Filter = ANISOTROPIC;
    MaxAnisotropy = 16; // 16배 이방성 필터링
    AddressU = clamp;
    AddressV = clamp;
};

sampler g_MaskSampler = sampler_state
{
    Filter = MIN_MAG_MIP_LINEAR;
    AddressU = CLAMP;
    AddressV = CLAMP;
};

SamplerState g_BorderSampler : register(s4) = sampler_state
{
    Filter = MIN_MAG_MIP_LINEAR;
    AddressU = BORDER;
    AddressV = BORDER;
    BorderColor = float4(0, 0, 0, 0); // 투명
};

BlendState BS_WBOIT
{
    BlendEnable[0] = true;
    SrcBlend = One;
    DestBlend = One;
    BlendOp = Add;

    // RT1에도 같은 설정 적용 (weight accumulation)
    BlendEnable[1] = true;
    SrcBlendAlpha = One;
    DestBlendAlpha = One;
    BlendOpAlpha = Add;
};

DepthStencilState DSS_WBOIT
{
    DepthEnable = true; // 깊이 테스트는 함
    DepthWriteMask = zero; // 깊이 쓰기 금지
    DepthFunc = less_equal;
};

DepthStencilState DSS_DISABLE
{
    DepthEnable = false;
    DepthWriteMask = zero;
};

BlendState BS_Disable
{
    BlendEnable[0] = false;
};

// WB_OIT
