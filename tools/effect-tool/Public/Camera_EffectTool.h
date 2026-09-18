#pragma once
#include "Client_Defines.h"
#include "Camera.h"
#include "PointParticle_Preview.h"

BEGIN(Client)

class CCamera_EffectTool final : public CCamera
{
#if defined(_DEBUG) || defined(EFFECT_TOOL)
public:
    typedef struct tagCameraFreeDesc : public CCamera::CAMERA_DESC
    {
        _float			fMouseSensor = {};
    }CAMERA_FREE_DESC;

private:
    CCamera_EffectTool(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    CCamera_EffectTool(const CCamera_EffectTool& Prototype);
public:
    virtual ~CCamera_EffectTool() = default;

public:
    virtual HRESULT Initialize_Prototype() override;
    virtual HRESULT Initialize(void* pArg) override;
    virtual void Priority_Update(_float fTimeDelta) override;
    virtual void Update(_float fTimeDelta) override;
    virtual void Last_Update(_float fTimeDelta) override;
    virtual HRESULT Render() override;

public:
    void Set_ActiveFollow(bool bActive) { m_bFollowActive = bActive; }
    bool Get_ActiveFollow() const { return m_bFollowActive; }
    void Set_FocusIndex(int index) { m_iCurrentFocusIndex = index; }
    int  Get_FocusIndex() const { return m_iCurrentFocusIndex; }
    bool Is_Following() const { return m_bFollowActive; }

    void Reset_Camera();
    void Set_InputEnabled(bool enabled) { m_bInputEnabled = enabled; }

public:
    void Add_Target(shared_ptr<CPointParticle_Preview> pTarget) {
        m_ParticlePreviews = pTarget;
    }

private:
    _float			m_fMouseSensor = { };
    bool m_bActive = false;
    bool m_bInputEnabled = true;
    bool m_bFollowActive = false;

private:
    shared_ptr<CPointParticle_Preview> m_ParticlePreviews;
    int m_iCurrentFocusIndex = 0;
    float m_fFocusDistance = 5.f;


public:
    static shared_ptr<CCamera_EffectTool> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    virtual shared_ptr<CGameObject> Clone(void* pArg) override;
#endif // _DEBUG
};

END
