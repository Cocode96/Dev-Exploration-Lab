#include "PointParticle_Preview.h"
#include "GameInstance.h"
#include "Json_Manager.h"

CPointParticle_Preview::CPointParticle_Preview(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CPartObject{ pDevice, pContext }
{
}

CPointParticle_Preview::CPointParticle_Preview(const CPointParticle_Preview& Prototype)
    : CPartObject{ Prototype }
{
}

HRESULT CPointParticle_Preview::Initialize_Prototype()
{
    return S_OK;
}

HRESULT CPointParticle_Preview::Initialize(void* pArg)
{
    // 툴에서 쓸것
    if (nullptr == pArg)
    {
        //PARTOBJECT_DESC* partDesc = static_cast<PARTOBJECT_DESC*>(pArg);
        //m_pParentWorldMatrix = partDesc->pParentWorldMatrix;

        PARTOBJECT_DESC tDesc{};
        tDesc.pGameObjectTag = L"PointParticle_Preview";
        tDesc.pParentWorldMatrix = nullptr; // 툴에서는 부모 월드 매트릭스가 필요 없으므로 nullptr로 설정

        if (FAILED(__super::Initialize(&tDesc)))
            return E_FAIL;

        if (FAILED(Ready_Components()))
            return E_FAIL;

        m_tPointDesc.OriginMax = _float3(1.f, 1.f, 1.f);
        m_tPointDesc.OriginMin = _float3(-1.f, -1.f, -1.f);
        m_tPointDesc.velocityMin = _float3(0.f, 0.f, 0.f);
        m_tPointDesc.velocityMax = _float3(0.f, 0.f, 0.f);
        m_tPointDesc.accelerationMin = _float3(0.f, 0.f, 0.f);
        m_tPointDesc.accelerationMax = _float3(0.f, 0.f, 0.f);
        m_tPointDesc.startColor = _float4(0.f, 1.f, 1.f, 1.f);
        m_tPointDesc.endColor = _float4(0.f, 1.f, 1.f, 1.f);
        m_tPointDesc.startSize = _float2(1.f, 1.f);
        m_tPointDesc.endSize = _float2(1.f, 1.f);
        m_tPointDesc.lifetimeMin = 10.f;
        m_tPointDesc.lifetimeMax = 10.f;

        return S_OK;
    }

    try
    {
        json rootJson;

        POINT_PARTICLE_GAMEOBJECT_DESC* pDesc = static_cast<POINT_PARTICLE_GAMEOBJECT_DESC*>(pArg);
        m_IsFollow = pDesc->IsFollow;

        CJson_Manager::GetInstance()->Load_Json(pDesc->szFilePath, rootJson);

        CPointParticle::POINT_PARTICLE_DESC tDesc{};

        // 문자열 필드
        CJson_Manager::Load_WString(pDesc->pGameObjectName, "GameObjectName", rootJson);
        pDesc->pGameObjectTag = pDesc->pGameObjectName.c_str(); // GameObject 태그 설정
        CJson_Manager::Load_WString(pDesc->ParticleComponentName, "ParticleComponentName", rootJson);
        CJson_Manager::Load_WString(pDesc->ShaderComponentName, "ShaderComponentName", rootJson);
        CJson_Manager::Load_WString(pDesc->TextureComponentName, "TextureComponentName", rootJson);

        // 루프 여부
        bool isLoop = false;
        if (rootJson.contains("IsLoop"))
            isLoop = rootJson["IsLoop"].get<bool>();

        // 파티클 설명
        if (rootJson.contains("PointDesc"))
        {
            const auto& descJson = rootJson["PointDesc"];

            auto LoadVec3 = [](const nlohmann::json& j) -> _float3 {
                return _float3{ j[0].get<float>(), j[1].get<float>(), j[2].get<float>() };
                };
            auto LoadVec4 = [](const nlohmann::json& j) -> _float4 {
                return _float4{ j[0].get<float>(), j[1].get<float>(), j[2].get<float>(), j[3].get<float>() };
                };
            auto LoadVec2 = [](const nlohmann::json& j) -> _float2 {
                return _float2{ j[0].get<float>(), j[1].get<float>() };
                };

            if (descJson.contains("OriginMin"))        tDesc.OriginMin = LoadVec3(descJson["OriginMin"]);
            if (descJson.contains("OriginMax"))        tDesc.OriginMax = LoadVec3(descJson["OriginMax"]);
            if (descJson.contains("VelocityMin"))      tDesc.velocityMin = LoadVec3(descJson["VelocityMin"]);
            if (descJson.contains("VelocityMax"))      tDesc.velocityMax = LoadVec3(descJson["VelocityMax"]);
            if (descJson.contains("AccelerationMin"))  tDesc.accelerationMin = LoadVec3(descJson["AccelerationMin"]);
            if (descJson.contains("AccelerationMax"))  tDesc.accelerationMax = LoadVec3(descJson["AccelerationMax"]);
            if (descJson.contains("StartColor"))       tDesc.startColor = LoadVec4(descJson["StartColor"]);
            if (descJson.contains("EndColor"))         tDesc.endColor = LoadVec4(descJson["EndColor"]);
            if (descJson.contains("StartSize"))        tDesc.startSize = LoadVec2(descJson["StartSize"]);
            if (descJson.contains("EndSize"))          tDesc.endSize = LoadVec2(descJson["EndSize"]);
            if (descJson.contains("LifetimeMin"))      tDesc.lifetimeMin = descJson["LifetimeMin"].get<float>();
            if (descJson.contains("LifetimeMax"))      tDesc.lifetimeMax = descJson["LifetimeMax"].get<float>();
            if (descJson.contains("SpeedMin"))         tDesc.speedMin = descJson["SpeedMin"].get<float>();
            if (descJson.contains("SpeedMax"))         tDesc.speedMax = descJson["SpeedMax"].get<float>();
        }

        if (rootJson.contains("SpriteUV"))
        {
            const auto& s = rootJson["SpriteUV"];
            SpriteUV spriteUV{};

            spriteUV.m_bUseSpriteSheet = s.value("UseSpriteSheet", false);
            spriteUV.m_iSpriteFrameX = s.value("FrameX", 0);
            spriteUV.m_iSpriteFrameY = s.value("FrameY", 0);
            spriteUV.m_iSpriteMaxX = s.value("MaxX", 1);
            spriteUV.m_iSpriteMaxY = s.value("MaxY", 1);
            spriteUV.m_fSpriteInterval = s.value("Interval", 0.f);

            if (s.contains("Offset") && s["Offset"].is_array())
                spriteUV.m_vSpriteUVOffset = _float2(s["Offset"][0], s["Offset"][1]);

            if (s.contains("Scale") && s["Scale"].is_array())
                spriteUV.m_vSpriteUVScale = _float2(s["Scale"][0], s["Scale"][1]);

            spriteUV.m_iActiveSRVIndex = s.value("ActiveSRVIndex", 0);
            spriteUV.m_iNumSRVs = s.value("NumSRVs", 1);

            if (s.contains("MaxValidFrameCount"))
                spriteUV.m_iMaxValidFrameCount = s.value("MaxValidFrameCount", -1);

            if (spriteUV.m_iMaxValidFrameCount == -1)
            {
                spriteUV.m_iMaxValidFrameCount = spriteUV.m_iSpriteMaxX * spriteUV.m_iSpriteMaxY;
            }

            Set_SpriteUV(spriteUV); // ← 반영
        }

        int instanceCount = 1;
        if (rootJson.contains("InstanceCount") && rootJson["InstanceCount"].is_number_integer())
            instanceCount = rootJson["InstanceCount"].get<int>();

        if (FAILED(__super::Initialize(pDesc)))
            return E_FAIL;

        if (FAILED(Ready_Components(pDesc, instanceCount)))
            return E_FAIL;

        m_bIsLoop = isLoop;

        // 적용
        Spawn_Particle(tDesc, isLoop);

        m_tPointDesc = tDesc; // 저장

        if (rootJson.contains("ShaderPass"))
            m_eShaderPass = rootJson["ShaderPass"];


        // WB_OIT 파라미터 로드
        if (rootJson.contains("WB_OIT"))
        {
            WB_OIT WBParams{};
            const auto& oitJson = rootJson["WB_OIT"];
            WBParams.AlphaMode = oitJson.value("AlphaMode", 0);
            WBParams.DepthMode = oitJson.value("DepthMode", 0);
            WBParams.kAlpha = oitJson.value("kAlpha", 0.0f);
            WBParams.kDepth = oitJson.value("kDepth", 0.0f);
            WBParams.pAlpha = oitJson.value("pAlpha", 0.0f);

            Set_WBParams(WBParams);
        }

        // BloomColor
        if (rootJson.contains("BloomColor"))
        {
            const auto& c = rootJson["BloomColor"];
            m_vBloomColor = _float4(c[0], c[1], c[2], c[3]);
        }

        // BloomStrength
        if (rootJson.contains("BloomStrength"))
        {
            m_fBloomStrength = rootJson["BloomStrength"].get<float>();
        }

        if (rootJson.contains("EmissiveStrength"))
        {
            m_fEmissiveStrength = rootJson["EmissiveStrength"].get<float>();
        }

        if (rootJson.contains("UseOrthoProjection"))
        {
            m_bUseOrthoProjection = rootJson["UseOrthoProjection"].get<bool>();
        }

        if (rootJson.contains("RenderGroup"))
        {
            m_eRenderGroup = static_cast<Engine::RENDERGROUP>(rootJson["RenderGroup"].get<int>());
        }

        if(rootJson.contains("UseLifeTime"))
        {
            m_bUseLifeTime = rootJson["UseLifeTime"].get<bool>();
        }

        if(rootJson.contains("LifeTime"))
        {
            m_fLifeTime = rootJson["LifeTime"].get<float>();
        }

        return S_OK;
    }
    catch (const std::exception& e)
    {
        OutputDebugStringA(("JSON Load Error: " + std::string(e.what()) + "\n").c_str());
        return E_FAIL;
    }
}

void CPointParticle_Preview::Priority_Update(_float fTimeDelta)
{
#if defined(_DEBUG) || defined(EFFECT_TOOL)
    if (m_bUseLifeTime)
    {
        m_fElapsedTime += fTimeDelta;

        if (m_fElapsedTime >= m_fLifeTime)
        {
            if(!m_bToolMode)
                Set_Active(false);
            else
                m_bToolModeActive = false; // 툴 모드에서는 비활성화만 함
        }
    }
#else // _DEBUG
    if (m_bUseLifeTime)
    {
        m_fElapsedTime += fTimeDelta;

        if (m_fElapsedTime >= m_fLifeTime)
        {
            Set_Active(false);
        }
    }
#endif

#if defined(_DEBUG) || defined(EFFECT_TOOL)
    if ((m_pPointParticleCom->IsDeadAllParticles(fTimeDelta) && !m_bToolMode))
    {
        Set_Active(false);
    }

#else
    if (m_pPointParticleCom->IsDeadAllParticles(fTimeDelta))
        Set_Active(false);
#endif
}

void CPointParticle_Preview::Update(_float fTimeDelta)
{
#if defined(_DEBUG) || defined(EFFECT_TOOL)
    if (!m_bToolModeActive)
        return;
#endif

    m_pPointParticleCom->Compute_Update(fTimeDelta);
    Sprite_Sheet_Update(fTimeDelta);
}

void CPointParticle_Preview::Last_Update(_float fTimeDelta)
{
#if defined(_DEBUG) || defined(EFFECT_TOOL)
    if (!m_bToolModeActive)
        return;
#endif

    if (m_pParentWorldMatrix != nullptr)
        XMStoreFloat4x4(&m_CombinedWorldMatrix, XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrix_Ptr()) * XMLoadFloat4x4(m_pParentWorldMatrix));

    auto self = dynamic_pointer_cast<CPointParticle_Preview>(shared_from_this());
    if (FAILED(m_pGameInstance->Add_RenderObject(m_eRenderGroup, self)))
        return;
}

HRESULT CPointParticle_Preview::Render()
{
    if (false == Is_Active())
        return S_OK;

    if (FAILED(Bind_ShaderResources()))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Begin(m_eShaderPass)))
        return E_FAIL;

    if (FAILED(m_pPointParticleCom->Render()))
        return E_FAIL;

    return S_OK;
}

void CPointParticle_Preview::Spawn_Particle(CPointParticle::POINT_PARTICLE_DESC tDesc, bool isLoop)
{
#if defined(_DEBUG) || defined(EFFECT_TOOL)
    m_bToolModeActive = true;
#endif
    m_bIsLoop = isLoop;
    m_fElapsedTime = 0.f; // 리셋
    m_SpriteDesc.m_iSpriteFrameX = 0;
    m_SpriteDesc.m_iSpriteFrameY = 0;
    m_SpriteDesc.m_fSpriteTimer = 0.f;
    m_SpriteDesc.m_vSpriteUVOffset = { 0.f, 0.f };
    m_SpriteDesc.m_vSpriteUVScale = {
        1.f / max(1, m_SpriteDesc.m_iSpriteMaxX),
        1.f / max(1, m_SpriteDesc.m_iSpriteMaxY)
    };
    if (m_pPointParticleCom)
    {
        m_pPointParticleCom->Spawn_Particle(tDesc, m_bIsLoop);
    }
    else
    {
        m_pGameInstance->Add_DebugMessage("Point Particle Component is not initialized.");
    }
}


void CPointParticle_Preview::Set_SpriteUV(const SpriteUV& spriteUV)
{
    m_SpriteDesc = spriteUV;

    // 낱장 텍스처 모드일 때 현재 선택된 텍스처 인덱스를 반영
    if (!spriteUV.m_bUseSpriteSheet)
    {
        const _uint index = static_cast<_uint>(spriteUV.m_iActiveSRVIndex);

        // SRV 개수 초과 접근 방지
        if (m_pTextureCom && index < m_pTextureCom->Get_NumSRVs())
        {

        }
        else
        {
            m_SpriteDesc.m_iActiveSRVIndex = 0; // 안전하게 초기화
        }
    }
}

#if defined(_DEBUG) || defined(EFFECT_TOOL)
_float3 CPointParticle_Preview::Get_CurrentParticlePositions(int index)
{
    _float3 vPosition = { 99999, 99999, 99999 };

    if (!m_pPointParticleCom)
        return vPosition;

    const auto& vAlivePositions = m_pPointParticleCom->Get_AliveParticlePositions();

    if (index < 0 || index >= static_cast<int>(vAlivePositions.size()))
    {
        // 인덱스가 유효 범위를 벗어난 경우
        m_pGameInstance->Add_DebugMessage("Invalid particle index: " + std::to_string(index));
        return vPosition;
    }

    return vAlivePositions[index];
}

_uint CPointParticle_Preview::Get_InstanceCount()
{
    return m_pPointParticleCom->Get_InstanceCount();
}

void CPointParticle_Preview::Replace_TextureComponent(const wstring& prototypeTag)
{
    if (m_pTextureCom)
    {
        m_pTextureCom.reset();
        m_Components.erase(TEXT("Com_Texture"));
    }

    auto newTex = CGameObject::Add_Component(LEVEL_STATIC, prototypeTag.c_str(), TEXT("Com_Texture"));
    if (newTex)
    {
        m_TextureComponentName = prototypeTag;
        m_pTextureCom = static_pointer_cast<CTexture>(newTex);
    }
    else
    {
        m_pGameInstance->Add_DebugMessage("Failed to replace texture component.");
    }
}

wstring CPointParticle_Preview::Get_TexturePrototypeTag() const
{
    return m_TextureComponentName;
}
#endif // _DEBUG

void CPointParticle_Preview::Active()
{

    if (m_pPointParticleCom)
    {
        if(m_pParentWorldMatrix != nullptr)
            XMStoreFloat4x4(&m_CombinedWorldMatrix, XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrix_Ptr()) * XMLoadFloat4x4(m_pParentWorldMatrix));

        Spawn_Particle(m_tPointDesc, m_bIsLoop);
        //m_pPointParticleCom->Spawn_Particle(m_tPointDesc, m_bIsLoop);
    }
}

void CPointParticle_Preview::Sprite_Sheet_Update(_float fTimeDelta)
{
    auto& uv = m_SpriteDesc;

    if (uv.m_bUseSpriteSheet)
    {
        uv.m_fSpriteTimer += fTimeDelta;
        if (uv.m_fSpriteTimer >= uv.m_fSpriteInterval)
        {
            uv.m_fSpriteTimer -= uv.m_fSpriteInterval;

            int frameIndex = uv.m_iSpriteFrameY * uv.m_iSpriteMaxX + uv.m_iSpriteFrameX + 1;

            // 유효 프레임까지만 재생
            if (uv.m_iMaxValidFrameCount > 0 && frameIndex >= uv.m_iMaxValidFrameCount)
            {
                uv.m_iSpriteFrameX = 0;
                uv.m_iSpriteFrameY = 0;
            }
            else
            {
                uv.m_iSpriteFrameX += 1;
                if (uv.m_iSpriteFrameX >= uv.m_iSpriteMaxX)
                {
                    uv.m_iSpriteFrameX = 0;
                    uv.m_iSpriteFrameY = (uv.m_iSpriteFrameY + 1) % uv.m_iSpriteMaxY;
                }
            }

            uv.m_vSpriteUVOffset = {
                static_cast<float>(uv.m_iSpriteFrameX) / uv.m_iSpriteMaxX,
                static_cast<float>(uv.m_iSpriteFrameY) / uv.m_iSpriteMaxY
            };
            uv.m_vSpriteUVScale = {
                1.f / uv.m_iSpriteMaxX,
                1.f / uv.m_iSpriteMaxY
            };
        }
    }
    else if (uv.m_iNumSRVs > 1)
    {
        uv.m_fSpriteTimer += fTimeDelta;
        if (uv.m_fSpriteTimer >= uv.m_fSpriteInterval)
        {
            uv.m_fSpriteTimer -= uv.m_fSpriteInterval;

            uv.m_iActiveSRVIndex = (uv.m_iActiveSRVIndex + 1) % uv.m_iNumSRVs;
        }

        uv.m_vSpriteUVOffset = { 0.f, 0.f };
        uv.m_vSpriteUVScale = { 1.f, 1.f };
    }
    else
    {
        // 단일 텍스처 모드 (UV는 기본값)
        uv.m_vSpriteUVOffset = { 0.f, 0.f };
        uv.m_vSpriteUVScale = { 1.f, 1.f };
    }
}

HRESULT CPointParticle_Preview::Ready_Components(POINT_PARTICLE_GAMEOBJECT_DESC* pDesc, int iInstanceCount)
{
    if (nullptr == pDesc)
    {
        if (auto component = CGameObject::Add_Component(LEVEL_STATIC, TEXT("Prototype_Component_Texture_Snow"), TEXT("Com_Texture")))
            m_pTextureCom = static_pointer_cast<CTexture>(component);
    }
    else
    {
        /* Com_Texture */
        m_TextureComponentName = pDesc->TextureComponentName;
        if (auto component = CGameObject::Add_Component(LEVEL_STATIC, m_TextureComponentName, TEXT("Com_Texture")))
            m_pTextureCom = static_pointer_cast<CTexture>(component);
    }

    /* Com_Shader */
    if (auto component = CGameObject::Add_Component(LEVEL_STATIC, TEXT("Prototype_Component_Shader_PointParticle"), TEXT("Com_Shader")))
        m_pShaderCom = static_pointer_cast<CShader>(component);

    /* Com_PointParticle */
    CPointParticle::PARTICLE_DESC PointParticleDesc{};
    PointParticleDesc.iNumInstance = iInstanceCount; // 인스턴스 개수
    if (auto component = CGameObject::Add_Component(LEVEL_STATIC, TEXT("Prototype_Component_PointParticle"), TEXT("Com_PointParticle"), &PointParticleDesc))
        m_pPointParticleCom = static_pointer_cast<CPointParticle>(component);

    return S_OK;
}

HRESULT CPointParticle_Preview::Bind_ShaderResources()
{
    if (m_pParentWorldMatrix == nullptr)
    {
        if (FAILED(m_pTransformCom->Bind_ShaderResource(m_pShaderCom, "g_WorldMatrix")))
            return E_FAIL;
    }
    else
    {
        if (FAILED(m_pShaderCom->Bind_Matrix("g_WorldMatrix", &m_CombinedWorldMatrix)))
            return E_FAIL;
    }


    if (m_bUseOrthoProjection)
    {
        _float4x4 orthoView, orthoProj;

        XMStoreFloat4x4(&orthoView, XMMatrixIdentity());
        XMStoreFloat4x4(&orthoProj, XMMatrixOrthographicLH(g_iWinSizeX, g_iWinSizeY, 0.f, 1000.f));

        m_pShaderCom->Bind_Matrix("g_ViewMatrix", &orthoView);
        m_pShaderCom->Bind_Matrix("g_ProjMatrix", &orthoProj);

        _float4 fakeCam = _float4(0.f, 0.f, -1.f, 1.f); // 카메라 방향 무시
        m_pShaderCom->Bind_RawValue("g_vCamPosition", &fakeCam, sizeof(_float4));
    }
    else
    {
        if (FAILED(m_pShaderCom->Bind_Matrix("g_ViewMatrix", m_pGameInstance->Get_Transform_Float4x4(CPipeLine::D3DTS_VIEW))))
            return E_FAIL;

        if (FAILED(m_pShaderCom->Bind_Matrix("g_ProjMatrix", m_pGameInstance->Get_Transform_Float4x4(CPipeLine::D3DTS_PROJ))))
            return E_FAIL;

        if (FAILED(m_pShaderCom->Bind_RawValue("g_vCamPosition", m_pGameInstance->Get_CamPosition(), sizeof(_float4))))
            return E_FAIL;
    }

    // 현재 선택된 SRV 인덱스로 바인딩
    _uint texIndex = m_SpriteDesc.m_bUseSpriteSheet ? 0 : static_cast<_uint>(m_SpriteDesc.m_iActiveSRVIndex);
    if (FAILED(m_pTextureCom->Bind_ShaderResource(m_pShaderCom, "g_DiffuseTexture", texIndex)))
        return E_FAIL;

    // UV 정보 전달 (Sprite Sheet 방식에만 의미 있지만 일단 항상 보냄)
    if (FAILED(m_pShaderCom->Bind_RawValue("g_UVOffset", &m_SpriteDesc.m_vSpriteUVOffset, sizeof(_float2))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_UVScale", &m_SpriteDesc.m_vSpriteUVScale, sizeof(_float2))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_WB", &m_tWBParams, sizeof(WB_OIT))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_BloomColor", &m_vBloomColor, sizeof(_float4))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_BloomStrength", &m_fBloomStrength, sizeof(_float))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_EmissiveStrength", &m_fEmissiveStrength, sizeof(_float))))
        return E_FAIL;

    // 파티클 StructuredBuffer 바인딩
    if (FAILED(m_pPointParticleCom->Bind_SRV(m_pShaderCom)))
        return E_FAIL;

    return S_OK;
}

shared_ptr<CPointParticle_Preview> CPointParticle_Preview::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pGameInstance = shared_ptr<CPointParticle_Preview>(new CPointParticle_Preview(pDevice, pContext));

    if (FAILED(pGameInstance->Initialize_Prototype()))
    {
        MSG_BOX("Failed to Create : CParticle_FireFly");
    }

    return pGameInstance;
}

shared_ptr<CGameObject> CPointParticle_Preview::Clone(void* pArg)
{
    auto pGameInstance = shared_ptr<CPointParticle_Preview>(new CPointParticle_Preview(*this));

    if (FAILED(pGameInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Clone : CParticle_FireFly");
    }

    return pGameInstance;
}
