#include "Camera_EffectTool.h"
#include "GameInstance.h"

#if defined(_DEBUG) || defined(EFFECT_TOOL)
CCamera_EffectTool::CCamera_EffectTool(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CCamera{ pDevice, pContext }
    , m_fMouseSensor{ 0.f }
{
}

CCamera_EffectTool::CCamera_EffectTool(const CCamera_EffectTool& Prototype)
    : CCamera{ Prototype }
    , m_fMouseSensor{ Prototype.m_fMouseSensor }
{
}

HRESULT CCamera_EffectTool::Initialize_Prototype()
{
    return S_OK;
}

HRESULT CCamera_EffectTool::Initialize(void* pArg)
{
    if (nullptr == pArg)
        return E_FAIL;

    CAMERA_FREE_DESC* pDesc = static_cast<CAMERA_FREE_DESC*>(pArg);
    m_fMouseSensor = pDesc->fMouseSensor;

    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    __super::Update_Camera();

    return S_OK;
}

void CCamera_EffectTool::Priority_Update(_float fTimeDelta)
{

}

void CCamera_EffectTool::Update(_float fTimeDelta)
{
    if (m_bInputEnabled && m_pGameInstance->Key_Down(DIK_TAB))
        m_bActive = !m_bActive;

    if (m_bFollowActive && m_ParticlePreviews)
    {
        _float3 vTargetPos = m_ParticlePreviews->Get_CurrentParticlePositions(m_iCurrentFocusIndex); // 함수 하나 만들어줘야 함
        _float3 vInvalid = { 99999, 99999, 99999 };
        if (vTargetPos.x == vInvalid.x &&
            vTargetPos.y == vInvalid.y &&
            vTargetPos.z == vInvalid.z)
        {
            m_pGameInstance->Add_DebugMessage("Camera Follow Failed: Invalid Particle Position");
            return;
        }
        else
        {
            XMVECTOR vTarget = XMLoadFloat3(&vTargetPos);
            XMVECTOR vOffset = XMVectorSet(0.f, 0.f, -m_fFocusDistance, 1.f);
            XMVECTOR vCam = vTarget + vOffset;

            _float4 vCamPos;
            XMStoreFloat4(&vCamPos, vCam);
            m_pTransformCom->Set_State(CTransform::STATE_POSITION, XMLoadFloat4(&vCamPos));
            m_pTransformCom->LookAt(XMVectorSetW(vTarget, 1.f));
            __super::Update_Camera();
        }
    }

    if (!m_bActive || !m_bInputEnabled)
        return;

    if (m_pGameInstance->Key_Pressing(DIK_W))
    {
        m_pTransformCom->Go_Straight(fTimeDelta);
    }
    if (m_pGameInstance->Key_Pressing(DIK_S))
    {
        m_pTransformCom->Go_Backward(fTimeDelta);
    }
    if (m_pGameInstance->Key_Pressing(DIK_A))
    {
        m_pTransformCom->Go_Left(fTimeDelta);
    }
    if (m_pGameInstance->Key_Pressing(DIK_D))
    {
        m_pTransformCom->Go_Right(fTimeDelta);
    }

    _long		MouseMove = {};

    if (MouseMove = m_pGameInstance->Get_DIMouseMove(MOUSEMOVESTATE::DIMS_X))
    {
        m_pTransformCom->Turn(XMVectorSet(0.f, 1.f, 0.f, 0.f), fTimeDelta * MouseMove * m_fMouseSensor);
    }

    if (MouseMove = m_pGameInstance->Get_DIMouseMove(MOUSEMOVESTATE::DIMS_Y))
    {
        m_pTransformCom->Turn(m_pTransformCom->Get_State(CTransform::STATE_RIGHT), fTimeDelta * MouseMove * m_fMouseSensor);
    }
    __super::Update_Camera();
}

void CCamera_EffectTool::Last_Update(_float fTimeDelta)
{
}

HRESULT CCamera_EffectTool::Render()
{
    return S_OK;
}

void CCamera_EffectTool::Reset_Camera()
{
    _float4 fEye = _float4(0.f, 3.f, -15.f, 1.f);
    _float3 fAt = _float3(0.f, 1.5f, 0.f);
    m_pTransformCom->Set_State(CTransform::STATE_POSITION, XMLoadFloat4(&fEye));
    m_pTransformCom->LookAt(XMVectorSetW(XMLoadFloat3(&fAt), 1.f));
    __super::Update_Camera();
}

shared_ptr<CCamera_EffectTool> CCamera_EffectTool::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pGameInstance = shared_ptr<CCamera_EffectTool>(new CCamera_EffectTool(pDevice, pContext));

    if (FAILED(pGameInstance->Initialize_Prototype()))
    {
        MSG_BOX("Failed to Create : CCamera_EffectTool");
    }
    return pGameInstance;
}

shared_ptr<CGameObject> CCamera_EffectTool::Clone(void* pArg)
{
    auto pGameInstance = shared_ptr<CCamera_EffectTool>(new CCamera_EffectTool(*this));

    if (FAILED(pGameInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Clone : CCamera_EffectTool");
    }

    return pGameInstance;
}
#endif
