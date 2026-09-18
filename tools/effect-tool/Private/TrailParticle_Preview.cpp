#include "TrailParticle_Preview.h"
#include "GameInstance.h"
#include "Json_Manager.h"

CTrailParticle_Preview::CTrailParticle_Preview(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CPartObject{ pDevice, pContext }
{
}

CTrailParticle_Preview::CTrailParticle_Preview(const CTrailParticle_Preview& Prototype)
    : CPartObject{ Prototype }
{
}

HRESULT CTrailParticle_Preview::Initialize_Prototype()
{
    return S_OK;
}

HRESULT CTrailParticle_Preview::Initialize(void* pArg)
{
    if (pArg == nullptr)
    {
        CPartObject::PARTOBJECT_DESC Desc{};
        Desc.pGameObjectTag = TEXT("GameObject_TrailParticle_Test");
        Desc.fSpeedPerSec = 10.f;
        Desc.fRotationPerSec = 10.f;
        Desc.pParentWorldMatrix = nullptr;

        if (FAILED(__super::Initialize(&Desc)))
            return E_FAIL;

        if (FAILED(Ready_Components()))
            return E_FAIL;

        CTrailParticle::TRAIL_PARTICLE_DESC tDesc{};
        tDesc.trailLength = 256;
        tDesc.fMaxLifetime = 10.f;
        tDesc.vStartColor = _float4(1.f, 0.f, 0.f, 1.f);
        tDesc.vEndColor = _float4(1.f, 1.f, 0.f, 0.f);
        tDesc.vSize = _float2(0.03f, 0.0001f);

        m_pTrailParticleCom->Spawn_Particle(tDesc, CTrailParticle::TRAIL_PASS_UPDATE, *m_pTransformCom->Get_WorldMatrix_Ptr());

        TRAIL_PARTICLE_GAMEOBJECT_DESC* pDesc = static_cast<TRAIL_PARTICLE_GAMEOBJECT_DESC*>(pArg);
        if(pDesc != nullptr && pDesc->pParentWorldMatrix != nullptr)
        {
            m_pParentWorldMatrix = pDesc->pParentWorldMatrix;
        }

        return S_OK;
    }
    else
    {
        TRAIL_PARTICLE_GAMEOBJECT_DESC* pDesc = static_cast<TRAIL_PARTICLE_GAMEOBJECT_DESC*>(pArg);

        if (FAILED(__super::Initialize(pDesc)))
            return E_FAIL;

        if (FAILED(Ready_Components(pDesc)))
            return E_FAIL;
    }
    return S_OK;
}

void CTrailParticle_Preview::Priority_Update(_float fTimeDelta)
{

#if defined(_DEBUG) || defined(EFFECT_TOOL)
    if (m_bToolMode)
    {
        if (m_pGameInstance->Key_Pressing(DIK_UP))
            m_pTransformCom->Go_Straight(fTimeDelta);
        if (m_pGameInstance->Key_Pressing(DIK_DOWN))
            m_pTransformCom->Go_Backward(fTimeDelta);

        // Y축 기준 회전 (좌우)
        if (m_pGameInstance->Key_Pressing(DIK_LEFT))
            m_pTransformCom->Turn(XMVectorSet(0.f, 1.f, 0.f, 0.f), -fTimeDelta);

        if (m_pGameInstance->Key_Pressing(DIK_RIGHT))
            m_pTransformCom->Turn(XMVectorSet(0.f, 1.f, 0.f, 0.f), fTimeDelta);

        // X축 기준 회전 (상하)
        if (m_pGameInstance->Key_Pressing(DIK_Q))
            m_pTransformCom->Turn(XMVectorSet(1.f, 0.f, 0.f, 0.f), -fTimeDelta);

        if (m_pGameInstance->Key_Pressing(DIK_E))
            m_pTransformCom->Turn(XMVectorSet(1.f, 0.f, 0.f, 0.f), fTimeDelta);

        if (m_pGameInstance->Key_Down(DIK_P))
            m_pTransformCom->Set_Position(_float3(0.f, 0.f, 0.f));
    }
#endif
}
void CTrailParticle_Preview::Update(_float fTimeDelta)
{
}

void CTrailParticle_Preview::Last_Update(_float fTimeDelta)
{
    if (m_pParentWorldMatrix)
        XMStoreFloat4x4(&m_CombinedWorldMatrix,
            XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrix_Ptr()) * XMLoadFloat4x4(m_pParentWorldMatrix));

    if (m_pTrailParticleCom && m_pParentWorldMatrix)
        m_pTrailParticleCom->Compute_Update(fTimeDelta, m_CombinedWorldMatrix);
    else if(m_pTrailParticleCom)
        m_pTrailParticleCom->Compute_Update(fTimeDelta, *m_pTransformCom->Get_WorldMatrix_Ptr());


    auto self = dynamic_pointer_cast<CTrailParticle_Preview>(shared_from_this());
    m_pGameInstance->Add_RenderObject(Engine::RENDERGROUP::RENDER_EFFECT, self);
}

HRESULT CTrailParticle_Preview::Render()
{
    if (FAILED(Bind_ShaderResources()))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Begin(0)))
        return E_FAIL;

    if (FAILED(m_pTrailParticleCom->Render()))
        return E_FAIL;

    return S_OK;
}

void CTrailParticle_Preview::Active()
{
    if (m_pParentWorldMatrix)
        XMStoreFloat4x4(&m_CombinedWorldMatrix,
            XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrix_Ptr()) * XMLoadFloat4x4(m_pParentWorldMatrix));
}

void CTrailParticle_Preview::Spawn_Particle(CTrailParticle::TRAIL_PARTICLE_DESC tDesc, CTrailParticle::TRAIL_COMPUTE_PASS eType, const _float4x4& vStartMatrix)
{
    if (m_pTrailParticleCom)
        m_pTrailParticleCom->Spawn_Particle(tDesc, eType, vStartMatrix);
}

#if defined(_DEBUG) || defined(EFFECT_TOOL)
_uint CTrailParticle_Preview::Get_InstanceCount()
{
    return m_pTrailParticleCom ? m_pTrailParticleCom->Get_InstanceCount() : 0;
}
#endif

HRESULT CTrailParticle_Preview::Ready_Components(TRAIL_PARTICLE_GAMEOBJECT_DESC* pDesc, int iInstanceCount)
{
    if (auto comp = CGameObject::Add_Component(LEVEL_STATIC, TEXT("Prototype_Component_Shader_TrailParticle"), TEXT("Com_Shader")))
        m_pShaderCom = static_pointer_cast<CShader>(comp);

    CParticleSystem::PARTICLE_DESC trailDesc{};
    trailDesc.iNumInstance = iInstanceCount;
    if (auto comp = CGameObject::Add_Component(LEVEL_STATIC, TEXT("Prototype_Component_TrailParticle"), TEXT("Com_TrailParticle"), &trailDesc))
        m_pTrailParticleCom = static_pointer_cast<CTrailParticle>(comp);

    return S_OK;
}

HRESULT CTrailParticle_Preview::Bind_ShaderResources()
{
    if (!m_pShaderCom)
        return E_FAIL;

    if (!m_pParentWorldMatrix)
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

    //if (FAILED(m_pShaderCom->Bind_RawValue("g_WB", &m_tWBParams, sizeof(WB_OIT))))
    //    return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_BloomColor", &m_vBloomColor, sizeof(_float4))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_BloomStrength", &m_fBloomStrength, sizeof(_float))))
        return E_FAIL;

    if (FAILED(m_pShaderCom->Bind_RawValue("g_EmissiveStrength", &m_fEmissiveStrength, sizeof(_float))))
        return E_FAIL;

    if (FAILED(m_pTrailParticleCom->Bind_SRV(m_pShaderCom)))
        return E_FAIL;

    return S_OK;
}

shared_ptr<CTrailParticle_Preview> CTrailParticle_Preview::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pGameInstance = shared_ptr<CTrailParticle_Preview>(new CTrailParticle_Preview(pDevice, pContext));

    if (FAILED(pGameInstance->Initialize_Prototype()))
    {
        MSG_BOX("Failed to Create : CTrailParticle_Preview");
    }

    return pGameInstance;
}

shared_ptr<CGameObject> CTrailParticle_Preview::Clone(void* pArg)
{
    auto pGameInstance = shared_ptr<CTrailParticle_Preview>(new CTrailParticle_Preview(*this));

    if (FAILED(pGameInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Clone : CTrailParticle_Preview");
    }

    return pGameInstance;
}
