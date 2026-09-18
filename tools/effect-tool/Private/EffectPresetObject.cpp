#include "EffectPresetObject.h"
#include "GameInstance.h"
#include "Json_Manager.h"

CEffectPresetObject::CEffectPresetObject(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CGameObject{ pDevice, pContext }
    , m_fAccumulatedTime{ 0.f }
    , m_bIsPlaying{ false }
{
}

CEffectPresetObject::CEffectPresetObject(const CEffectPresetObject& Prototype)
    : CGameObject{ Prototype }
{
}

CEffectPresetObject::~CEffectPresetObject()
{
}



HRESULT CEffectPresetObject::Initialize_Prototype()
{
    return S_OK;
}

HRESULT CEffectPresetObject::Initialize(void* pArg)
{
    if (nullptr == pArg)
    {
        m_pGameInstance->Add_DebugMessage("CEffectPresetObject::Initialize - pArg is null");
        m_pParentWorldMatrix = nullptr;
        XMStoreFloat4x4(& m_OffsetMatrix, XMMatrixIdentity());
        m_pBindBoneMatrix = nullptr;
        return E_FAIL;
    }

    GAMEOBJECT_DESC tGameObjectDesc{};
    tGameObjectDesc.pGameObjectTag = L"EffectPresetObject"; // 디폴트 태그 설정
    tGameObjectDesc.fSpeedPerSec = 0.f; // 초기 속도는 0으로 설정
    tGameObjectDesc.fRotationPerSec = 0.f; // 초기 회전 속도는 0으로 설정

    if (FAILED(__super::Initialize(&tGameObjectDesc)))
        return E_FAIL;

    EFFECT_PRESET_DESC* pDesc = static_cast<EFFECT_PRESET_DESC*>(pArg);

    m_pParentWorldMatrix = pDesc->pParentWorldMatrix;
    m_OffsetMatrix = pDesc->offsetMatrix;

    m_pBindBoneMatrix = pDesc->pBoneSocketMatrix;

    m_IsFollow = pDesc->isFollow;

    if (FAILED(Ready_EffectObject(pDesc)))
    {
        m_pGameInstance->Add_DebugMessage("CEffectPresetObject::Ready_EffectObject is Failed");
        return E_FAIL;
    }

    Set_Active(false); // 초기에는 비활성화 상태로 시작

    m_bHasBeenActivated.resize(m_ParticleObjects.size(), false);

    return S_OK;
}

void CEffectPresetObject::Priority_Update(_float fTimeDelta)
{
    // 전체 다 죽었으면 자기 자신도 죽이기
    if (m_bIsPlaying && Is_AllParticleDeactive())
    {
        Set_Active(false); // 또는 Set_Dead(true);
        m_bIsPlaying = false;
    }

    if (m_bIsPlaying)
        m_fAccumulatedTime += fTimeDelta;

    for (size_t i = 0; i < m_ParticleObjects.size(); ++i)
    {
        if (!m_ParticleObjects[i])
            continue;

        if (!m_ParticleObjects[i]->Is_Active()
            && m_fAccumulatedTime >= m_ObjectDelay[i]
            && !m_bHasBeenActivated[i]) // 아직 한 번도 살린 적 없는 경우만
        {
            m_ParticleObjects[i]->Set_Active(true);
            m_bHasBeenActivated[i] = true;
        }

        // 활성화된 것만 업데이트
        if (m_ParticleObjects[i]->Is_Active())
        {
            m_ParticleObjects[i]->Priority_Update(fTimeDelta);
        }
    }
}

void CEffectPresetObject::Update(_float fTimeDelta)
{
    for (auto& particleObject : m_ParticleObjects)
    {
        if (particleObject && particleObject->Is_Active())
            particleObject->Update(fTimeDelta);
    }
}

void CEffectPresetObject::Last_Update(_float fTimeDelta)
{
    // 지원 : Animation Effect에서 위치 제어
    if (m_IsFollow)
    {
        if (m_pBindBoneMatrix)
            XMStoreFloat4x4(&m_CombinedWorldMatrix, XMLoadFloat4x4(m_pBindBoneMatrix) * XMLoadFloat4x4(&m_OffsetMatrix) * XMLoadFloat4x4(m_pParentWorldMatrix));
        else if (m_pParentWorldMatrix)
            XMStoreFloat4x4(&m_CombinedWorldMatrix, XMLoadFloat4x4(&m_OffsetMatrix) * XMLoadFloat4x4(m_pParentWorldMatrix));
    }

    for (auto& particleObject : m_ParticleObjects)
    {
        if (particleObject && particleObject->Is_Active())
            particleObject->Last_Update(fTimeDelta);
    }
}

HRESULT CEffectPresetObject::Render()
{
    return S_OK;
}

void CEffectPresetObject::Active()
{
    m_fAccumulatedTime = 0.f;
    m_bIsPlaying = true;

    for (size_t i = 0; i < m_ParticleObjects.size(); ++i)
    {
        if (!m_ParticleObjects[i])
            continue;

        m_ParticleObjects[i]->Set_Active(false);
        m_bHasBeenActivated[i] = false;

        if (m_ObjectDelay[i] <= 0.f)
        {
            m_ParticleObjects[i]->Set_Active(true);
            m_bHasBeenActivated[i] = true; // 이거 안 하면 다음 프레임에 또 Set_Active 됨
        }
    }

    // 지원 : Animation Effect에서 Follow 해제되어 있을 경우 처음 한 번 위치 조정하기 위함
    if (!m_IsFollow)
    {
        if (m_pBindBoneMatrix)
            XMStoreFloat4x4(&m_CombinedWorldMatrix, XMLoadFloat4x4(m_pBindBoneMatrix) * XMLoadFloat4x4(&m_OffsetMatrix) * XMLoadFloat4x4(m_pParentWorldMatrix));
        else if (m_pParentWorldMatrix)
            XMStoreFloat4x4(&m_CombinedWorldMatrix, XMLoadFloat4x4(&m_OffsetMatrix) * XMLoadFloat4x4(m_pParentWorldMatrix));
    }
}

void CEffectPresetObject::Deactive()
{
    m_fAccumulatedTime = 0.f;
    m_bIsPlaying = false;
    for (auto& particleObject : m_ParticleObjects)
    {
        if (particleObject)
            particleObject->Set_Active(false);
    }
}

void CEffectPresetObject::Detach_FromParentAndFixPosition()
{
    // 현재 부모와 본 매트릭스를 적용한 최종 행렬을 계산
    _matrix parentMatrix = m_pParentWorldMatrix ? XMLoadFloat4x4(m_pParentWorldMatrix) : XMMatrixIdentity();
    _matrix boneMatrix = m_pBindBoneMatrix ? XMLoadFloat4x4(m_pBindBoneMatrix) : XMMatrixIdentity();
    _matrix offsetMatrix = XMLoadFloat4x4(&m_OffsetMatrix);

    // 최종 월드 행렬 계산
    _matrix combinedMatrix = offsetMatrix * boneMatrix * parentMatrix;

    // 현재 위치로 고정
    m_pTransformCom->Set_WorldMatrix(combinedMatrix);

    // 부모 포인터 제거 → 더 이상 따라가지 않음
    m_pParentWorldMatrix = nullptr;
    m_pBindBoneMatrix = nullptr;

    // 모든 파티클 오브젝트에도 부모 포인터 제거
    for (auto& obj : m_ParticleObjects)
    {
        if (obj)
            obj->Set_ParentMatrixPointer(nullptr);
    }

    m_IsFollow = false;
}

HRESULT CEffectPresetObject::Ready_EffectObject(EFFECT_PRESET_DESC* pDesc)
{
    // JSON 파일에서 각각의 이펙트 오브젝트의 JSON 경로를 읽어옵니다.
    // 읽어온 경로의 타입으로 게임오브젝트를 만들어 이녀석이 가지고있는닷
    json root;
    if (FAILED(CJson_Manager::GetInstance()->Load_Json(pDesc->szFilePath, root)))
    {
        m_pGameInstance->Add_DebugMessage("Failed to load JSON: " + To_String(pDesc->szFilePath));
        return E_FAIL;
    }

    const json& subEffects = root["SubEffects"];
    for (const auto& effect : subEffects)
    {
        shared_ptr<CPartObject> pEffect = nullptr;
        std::string typeStr = effect["Type"].get<string>();
        // CGame_Manager::GetInstance()->Get_CurrentLevel()
        if (typeStr == "Point")
        {
            CPointParticle_Preview::POINT_PARTICLE_GAMEOBJECT_DESC pointDesc = {};
            pointDesc.szFilePath = L"../Bin/DataFiles/EffectPresets/" + To_WString(effect["FileName"].get<string>());
            if (m_pParentWorldMatrix == nullptr)
                pointDesc.pParentWorldMatrix = nullptr;
            else
                pointDesc.pParentWorldMatrix = &m_CombinedWorldMatrix;
            pointDesc.IsFollow = pDesc->isFollow;
            pEffect = dynamic_pointer_cast<CPartObject>(m_pGameInstance->Clone_Prototype(PROTOTYPE::PROTOTYPE_GAMEOBJECT, LEVEL_STATIC, L"Prototype_GameObject_PointParticle_Preview", &pointDesc));
            m_ParticleObjects.push_back(pEffect);

            if (effect.contains("Delay"))
            {
                _float delay = effect["Delay"].get<float>();
                m_ObjectDelay.push_back(delay);
            }
            else
            {
                m_ObjectDelay.push_back(0.f); // 기본값 0
            }

        }
        else if (typeStr == "Quad")
        {
            CQuadParticle_Preview::QUAD_PARTICLE_GAMEOBJECT_DESC quadDesc = {};
            quadDesc.szFilePath = L"../Bin/DataFiles/EffectPresets/" + To_WString(effect["FileName"].get<string>());
            if (m_pParentWorldMatrix == nullptr)
                quadDesc.pParentWorldMatrix = nullptr;
            else
                quadDesc.pParentWorldMatrix = &m_CombinedWorldMatrix;
            quadDesc.IsFollow = pDesc->isFollow;
            pEffect = dynamic_pointer_cast<CPartObject>(m_pGameInstance->Clone_Prototype(PROTOTYPE::PROTOTYPE_GAMEOBJECT, LEVEL_STATIC, L"Prototype_GameObject_QuadParticle_Preview", &quadDesc));
            m_ParticleObjects.push_back(pEffect);

            if (effect.contains("Delay"))
            {
                _float delay = effect["Delay"].get<float>();
                m_ObjectDelay.push_back(delay);
            }
            else
            {
                m_ObjectDelay.push_back(0.f); // 기본값 0
            }
        }
        else if (typeStr == "Trail")
        {
            CTrailParticle_Preview::TRAIL_PARTICLE_GAMEOBJECT_DESC trailDesc = {};
            trailDesc.szFilePath = L"../Bin/DataFiles/EffectPresets/" + To_WString(effect["FileName"].get<string>());
            if (m_pParentWorldMatrix == nullptr)
                trailDesc.pParentWorldMatrix = nullptr;
            else
                trailDesc.pParentWorldMatrix = &m_CombinedWorldMatrix;
            pEffect = dynamic_pointer_cast<CPartObject>(m_pGameInstance->Clone_Prototype(PROTOTYPE::PROTOTYPE_GAMEOBJECT, LEVEL_STATIC, L"Prototype_GameObject_TrailParticle_Preview", &trailDesc));
            m_ParticleObjects.push_back(pEffect);

            if (effect.contains("Delay"))
            {
                _float delay = effect["Delay"].get<float>();
                m_ObjectDelay.push_back(delay);
            }
            else
            {
                m_ObjectDelay.push_back(0.f); // 기본값 0
            }
        }
        else if (typeStr == "Mesh")
        {
            CMeshEffect_Preview::MESH_EFFECT_DESC meshDesc = {};
            meshDesc.szFilePath = L"../Bin/DataFiles/EffectPresets/" + To_WString(effect["FileName"].get<string>());
            if (m_pParentWorldMatrix == nullptr)
                meshDesc.pParentWorldMatrix = nullptr;
            else
                meshDesc.pParentWorldMatrix = &m_CombinedWorldMatrix;
            meshDesc.IsFollow = pDesc->isFollow;
            pEffect = dynamic_pointer_cast<CPartObject>(m_pGameInstance->Clone_Prototype(PROTOTYPE::PROTOTYPE_GAMEOBJECT, LEVEL_STATIC, L"Prototype_GameObject_MeshEffect_Preview", &meshDesc));
            m_ParticleObjects.push_back(pEffect);
            if (effect.contains("Delay"))
            {
                _float delay = effect["Delay"].get<float>();
                m_ObjectDelay.push_back(delay);
            }
            else
            {
                m_ObjectDelay.push_back(0.f); // 기본값 0
            }
        }
        else
            continue;
    }


    for (auto& particleObject : m_ParticleObjects)
    {
        if (particleObject)
            particleObject->Set_Active(false);
    }

    return S_OK;
}

_bool CEffectPresetObject::Is_AllParticleDeactive() const
{
    for (size_t i = 0; i < m_ParticleObjects.size(); ++i)
    {
        const auto& obj = m_ParticleObjects[i];
        if (!obj) continue;

        if (obj->Is_Active())
        {
            return false;
        }
    }

    return true;
}

#if defined(_DEBUG) || defined(EFFECT_TOOL)
void CEffectPresetObject::Set_ToolMode(_bool bToolMode)
{
    m_bToolMode = bToolMode;
    // 가지고있는 모든 파티클 툴모드
    for (auto& particleObject : m_ParticleObjects)
    {
        if (auto pPoint = dynamic_pointer_cast<CPointParticle_Preview>(particleObject))
            pPoint->Set_ToolMode(bToolMode);
        else if (auto pQuad = dynamic_pointer_cast<CQuadParticle_Preview>(particleObject))
            pQuad->Set_ToolMode(bToolMode);
        else if (auto pTrail = dynamic_pointer_cast<CTrailParticle_Preview>(particleObject))
            pTrail->Set_ToolMode(bToolMode);
        else if (auto pMesh = dynamic_pointer_cast<CMeshEffect_Preview>(particleObject))
            pMesh->Set_ToolMode(bToolMode);
    }
}
#endif

shared_ptr<CEffectPresetObject> CEffectPresetObject::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pGameInstance = shared_ptr<CEffectPresetObject>(new CEffectPresetObject(pDevice, pContext));

    if (FAILED(pGameInstance->Initialize_Prototype()))
    {
        MSG_BOX("Failed to Create : CEffectPresetObject");
    }

    return pGameInstance;
}

shared_ptr<CGameObject> CEffectPresetObject::Clone(void* pArg)
{
    auto pGameInstance = shared_ptr<CEffectPresetObject>(new CEffectPresetObject(*this));

    if (FAILED(pGameInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Clone : CEffectPresetObject");
    }

    return pGameInstance;
}
