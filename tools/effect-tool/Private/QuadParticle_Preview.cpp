#include "QuadParticle_Preview.h"
#include "GameInstance.h"
#include "Json_Manager.h"

CQuadParticle_Preview::CQuadParticle_Preview(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CPartObject{ pDevice, pContext }
{
}

CQuadParticle_Preview::CQuadParticle_Preview(const CQuadParticle_Preview& Prototype)
    : CPartObject{ Prototype }
{
}

HRESULT CQuadParticle_Preview::Initialize_Prototype()
{
    return S_OK;
}

HRESULT CQuadParticle_Preview::Initialize(void* pArg)
{
    if (pArg == nullptr)
    {
        // 기본 초기화
        CPartObject::PARTOBJECT_DESC Desc{};
        Desc.pGameObjectTag = TEXT("GameObject_Quad_Particle_Test");
        Desc.fSpeedPerSec = 0.f;
        Desc.fRotationPerSec = 0.f;
        Desc.pParentWorldMatrix = nullptr; // 툴에서는 부모 월드 매트릭스가 필요 없으므로 nullptr로 설정

        if (FAILED(__super::Initialize(&Desc)))
            return E_FAIL;

        if (FAILED(Ready_Components()))
            return E_FAIL;

        CQuadParticle::QUAD_PARTICLE_DESC tDesc{};
        m_pQuadParticleCom->Spawn_Particle(tDesc, m_bIsLoop);

        return S_OK;
    }

    try
    {
        json rootJson;
        QUAD_PARTICLE_GAMEOBJECT_DESC* pDesc = static_cast<QUAD_PARTICLE_GAMEOBJECT_DESC*>(pArg);
        m_IsFollow = pDesc->IsFollow;

        // JSON 로드
        CJson_Manager::GetInstance()->Load_Json(pDesc->szFilePath, rootJson);

        // 문자열 필드
        CJson_Manager::Load_WString(pDesc->pGameObjectName, "GameObjectName", rootJson);
        pDesc->pGameObjectTag = pDesc->pGameObjectName.c_str(); // GameObject 태그 설정
        CJson_Manager::Load_WString(pDesc->ParticleComponentName, "ParticleComponentName", rootJson);
        CJson_Manager::Load_WString(pDesc->ShaderComponentName, "ShaderComponentName", rootJson);
        CJson_Manager::Load_WString(pDesc->TextureComponentName, "TextureComponentName", rootJson);

        bool isLoop = rootJson.value("IsLoop", false);

        auto LoadVec3 = [](const nlohmann::json& j) -> _float3 {
            return _float3{ j[0].get<float>(), j[1].get<float>(), j[2].get<float>() };
            };
        auto LoadVec4 = [](const nlohmann::json& j) -> _float4 {
            return _float4{ j[0].get<float>(), j[1].get<float>(), j[2].get<float>(), j[3].get<float>() };
            };
        auto LoadVec2 = [](const nlohmann::json& j) -> _float2 {
            return _float2{ j[0].get<float>(), j[1].get<float>() };
            };

        // 파티클 디스크립션 파싱
        CQuadParticle::QUAD_PARTICLE_DESC tDesc{};
        if (rootJson.contains("QuadDesc"))
        {
            const auto& j = rootJson["QuadDesc"];
            tDesc.OriginMin = LoadVec3(j["OriginMin"]);
            tDesc.OriginMax = LoadVec3(j["OriginMax"]);
            tDesc.VelocityMin = LoadVec3(j["VelocityMin"]);
            tDesc.VelocityMax = LoadVec3(j["VelocityMax"]);
            tDesc.AccelMin = LoadVec3(j["AccelMin"]);
            tDesc.AccelMax = LoadVec3(j["AccelMax"]);
            tDesc.RotationMin = LoadVec3(j["RotationMin"]);
            tDesc.RotationMax = LoadVec3(j["RotationMax"]);
            tDesc.AngularVelMin = LoadVec3(j["AngularVelMin"]);
            tDesc.AngularVelMax = LoadVec3(j["AngularVelMax"]);
            tDesc.ColorMin = LoadVec4(j["ColorMin"]);
            tDesc.ColorMax = LoadVec4(j["ColorMax"]);
            tDesc.SizeMin = LoadVec2(j["SizeMin"]);
            tDesc.SizeMax = LoadVec2(j["SizeMax"]);
            tDesc.SpeedMin = j["SpeedMin"];
            tDesc.SpeedMax = j["SpeedMax"];
            tDesc.LifetimeMin = j["LifetimeMin"];
            tDesc.LifetimeMax = j["LifetimeMax"];
        }

        int instanceCount = rootJson.value("InstanceCount", 100);

        if (FAILED(__super::Initialize(pDesc)))
            return E_FAIL;

        if (FAILED(Ready_Components(pDesc, instanceCount)))
            return E_FAIL;

        // SpriteUV 로딩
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

            Set_SpriteUV(spriteUV);
        }

        if (rootJson.contains("VertexType"))
            m_eVertexType = rootJson["VertexType"];

#if defined(_DEBUG) || defined(EFFECT_TOOL)
        if(m_eVertexType == CQuadParticle::QUAD_PARTICLE_VERTEX_TYPE::CROSS)
            m_pQuadParticleCom->Set_VertexIndexBuffer_ByType(m_eVertexType);
#endif

        // 파티클 스폰
        m_pQuadParticleCom->Spawn_Particle(tDesc, isLoop);

        m_tQuadDesc = tDesc; // 저장
        m_bIsLoop = isLoop;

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

        if (rootJson.contains("UseLifeTime"))
        {
            m_bUseLifeTime = rootJson["UseLifeTime"].get<bool>();
        }

        if (rootJson.contains("LifeTime"))
        {
            m_fLifeTime = rootJson["LifeTime"].get<float>();
        }

        return S_OK;
    }
    catch (const std::exception& e)
    {
        OutputDebugStringA(("Quad JSON Load Error: " + std::string(e.what()) + "\n").c_str());
        return E_FAIL;
    }
}

void CQuadParticle_Preview::Priority_Update(_float fTimeDelta)
{
#if defined(_DEBUG) || defined(EFFECT_TOOL)
    if (m_bUseLifeTime)
    {
        m_fElapsedTime += fTimeDelta;

        if (m_fElapsedTime >= m_fLifeTime)
        {
            if (!m_bToolMode)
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
    if (m_pQuadParticleCom->IsDeadAllParticles(fTimeDelta) && !m_bToolMode)
        Set_Active(false);
#else
    if (m_pQuadParticleCom->IsDeadAllParticles(fTimeDelta))
        Set_Active(false);
#endif
}

void CQuadParticle_Preview::Update(_float fTimeDelta)
{
#if defined(_DEBUG) || defined(EFFECT_TOOL)
    if (!m_bToolModeActive)
        return;
#endif

    m_pQuadParticleCom->Compute_Update(fTimeDelta);
    Sprite_Sheet_Update(fTimeDelta);
}

void CQuadParticle_Preview::Last_Update(_float fTimeDelta)
{
#if defined(_DEBUG) || defined(EFFECT_TOOL)
    if (!m_bToolModeActive)
        return;
#endif

    if (m_pParentWorldMatrix != nullptr)
        XMStoreFloat4x4(&m_CombinedWorldMatrix, XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrix_Ptr()) * XMLoadFloat4x4(m_pParentWorldMatrix));

    auto self = dynamic_pointer_cast<CQuadParticle_Preview>(shared_from_this());
    if (FAILED(m_pGameInstance->Add_RenderObject(Engine::RENDERGROUP::RENDER_EFFECT, self)))
        return;
}

HRESULT CQuadParticle_Preview::Render()
{
    if (false == Is_Active())
        return S_OK;

    if (FAILED(Bind_ShaderResources()))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Begin(m_eShaderPass)))
    {
        m_pGameInstance->Add_DebugMessage("Quad Particle Shader Begin Failed");
        return E_FAIL;
    }

    if (FAILED(m_pQuadParticleCom->Render()))
        return E_FAIL;

    return S_OK;
}

void CQuadParticle_Preview::Spawn_Particle(CQuadParticle::QUAD_PARTICLE_DESC tDesc, bool isLoop)
{
#if defined(_DEBUG) || defined(EFFECT_TOOL)
    m_bToolModeActive = true;
#endif
    m_bIsLoop = isLoop;
    m_fElapsedTime = 0.f; // 리셋
    m_bIsLoop = isLoop;
    m_SpriteDesc.m_iSpriteFrameX = 0;
    m_SpriteDesc.m_iSpriteFrameY = 0;
    m_SpriteDesc.m_fSpriteTimer = 0.f;
    m_SpriteDesc.m_vSpriteUVOffset = { 0.f, 0.f };
    m_SpriteDesc.m_vSpriteUVScale = {
        1.f / max(1, m_SpriteDesc.m_iSpriteMaxX),
        1.f / max(1, m_SpriteDesc.m_iSpriteMaxY)
    };
    if (m_pQuadParticleCom)
    {
        m_pQuadParticleCom->Spawn_Particle(tDesc, isLoop);
    }
    else
    {
        m_pGameInstance->Add_DebugMessage("Point Particle Component is not initialized.");
    }
}

_float3 CQuadParticle_Preview::Get_CurrentParticlePositions(int index)
{
    _float3 vPosition = { 99999, 99999, 99999 };

    if (!m_pQuadParticleCom)
        return vPosition;

    const auto& vAlivePositions = m_pQuadParticleCom->Get_AliveParticlePositions();

    if (index < 0 || index >= static_cast<int>(vAlivePositions.size()))
    {
        // 인덱스가 유효 범위를 벗어난 경우
        m_pGameInstance->Add_DebugMessage("Invalid particle index: " + std::to_string(index));
        return vPosition;
    }

    return vAlivePositions[index];
}

_uint CQuadParticle_Preview::Get_InstanceCount()
{
    return m_pQuadParticleCom->Get_InstanceCount();
}

void CQuadParticle_Preview::Replace_TextureComponent(const wstring& prototypeTag)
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

void CQuadParticle_Preview::Sprite_Sheet_Update(_float fTimeDelta)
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

void CQuadParticle_Preview::Active()
{
    if (m_pQuadParticleCom)
    {
        if(m_pParentWorldMatrix != nullptr)
            XMStoreFloat4x4(&m_CombinedWorldMatrix, XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrix_Ptr()) * XMLoadFloat4x4(m_pParentWorldMatrix));

        Spawn_Particle(m_tQuadDesc, m_bIsLoop);
        //m_pQuadParticleCom->Spawn_Particle(m_tQuadDesc, m_bIsLoop);
    }
}

#if defined(_DEBUG) || defined(EFFECT_TOOL)
void CQuadParticle_Preview::Set_VertexType(CQuadParticle::QUAD_PARTICLE_VERTEX_TYPE eType)
{
    m_eVertexType = eType;
    m_pQuadParticleCom->Set_VertexIndexBuffer_ByType(m_eVertexType);
}
#endif

HRESULT CQuadParticle_Preview::Ready_Components(QUAD_PARTICLE_GAMEOBJECT_DESC* pDesc, int iInstanceCount)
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
    if (auto component = CGameObject::Add_Component(LEVEL_STATIC, TEXT("Prototype_Component_Shader_QuadParticle"), TEXT("Com_Shader")))
        m_pShaderCom = static_pointer_cast<CShader>(component);

    /* Com_PointParticle */
    CParticleSystem::PARTICLE_DESC PointParticleDesc{};
    PointParticleDesc.iNumInstance = iInstanceCount; // 인스턴스 개수
    if (auto component = CGameObject::Add_Component(LEVEL_STATIC, TEXT("Prototype_Component_QuadParticle"), TEXT("Com_QuadParticle"), &PointParticleDesc))
        m_pQuadParticleCom = static_pointer_cast<CQuadParticle>(component);

    return S_OK;
}

HRESULT CQuadParticle_Preview::Bind_ShaderResources()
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

    if (FAILED(m_pShaderCom->Bind_Matrix("g_ViewMatrix", m_pGameInstance->Get_Transform_Float4x4(CPipeLine::D3DTS_VIEW))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_Matrix("g_ProjMatrix", m_pGameInstance->Get_Transform_Float4x4(CPipeLine::D3DTS_PROJ))))
        return E_FAIL;

    //if (FAILED(m_pShaderCom->Bind_RawValue("g_vCamPosition", m_pGameInstance->Get_CamPosition(), sizeof(_float4))))
    //    return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_vSpriteUVOffset", &m_SpriteDesc.m_vSpriteUVOffset, sizeof(_float2))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_vSpriteUVScale", &m_SpriteDesc.m_vSpriteUVScale, sizeof(_float2))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_WB", &m_tWBParams, sizeof(WB_OIT))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_BloomColor", &m_vBloomColor, sizeof(_float4))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_BloomStrength", &m_fBloomStrength, sizeof(_float))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_EmissiveStrength", &m_fEmissiveStrength, sizeof(_float))))
        return E_FAIL;

    _uint texIndex = m_SpriteDesc.m_bUseSpriteSheet ? 0 : m_SpriteDesc.m_iActiveSRVIndex;
    if (FAILED(m_pTextureCom->Bind_ShaderResource(m_pShaderCom, "g_DiffuseTexture", texIndex)))
        return E_FAIL;

    if (FAILED(m_pQuadParticleCom->Bind_SRV(m_pShaderCom)))
        return E_FAIL;

    return S_OK;
}

shared_ptr<CQuadParticle_Preview> CQuadParticle_Preview::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pGameInstance = shared_ptr<CQuadParticle_Preview>(new CQuadParticle_Preview(pDevice, pContext));

    if (FAILED(pGameInstance->Initialize_Prototype()))
    {
        MSG_BOX("Failed to Create : CQuadParticle_Preview");
    }

    return pGameInstance;
}

shared_ptr<CGameObject> CQuadParticle_Preview::Clone(void* pArg)
{
    auto pGameInstance = shared_ptr<CQuadParticle_Preview>(new CQuadParticle_Preview(*this));

    if (FAILED(pGameInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Clone : CQuadParticle_Preview");
    }

    return pGameInstance;
}
