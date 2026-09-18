#pragma once
#include "Client_Defines.h"
#include "GameObject.h"

#include "PointParticle_Preview.h"
#include "QuadParticle_Preview.h"
#include "TrailParticle_Preview.h"
#include "MeshEffect_Preview.h"

BEGIN(Client)

class CEffectPresetObject final : public CGameObject
{
public:
    enum PRESET_TYPE { POINT, QUAD, TRAIL, MESH };

    typedef struct tagEffectPresetDesc
    {
        std::wstring szFilePath; // JSON 파일 경로
        const _float4x4* pParentWorldMatrix = nullptr; // 부모 월드 행렬 (옵션)
        const _float4x4* pBoneSocketMatrix = nullptr;
        _float4x4 offsetMatrix = {}; // 오프셋 행렬 (옵션)
        _bool isFollow = {};
    }EFFECT_PRESET_DESC;


private:
    CEffectPresetObject(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    CEffectPresetObject(const CEffectPresetObject& Prototype);
public:
    virtual ~CEffectPresetObject();

public:
    weak_ptr<CTransform> Get_Transform() const { return m_pTransformCom; }
    void Set_ParentMatrixFromTransform()
    {
        for (auto& obj : m_ParticleObjects)
        {
            if (obj)
                obj->Set_ParentMatrixPointer(m_pTransformCom->Get_WorldMatrix_Ptr()); // ← 이 함수를 각 CPartObject에 구현해야 함
        }
    }
    void Set_ParentMatrixFromTransformFollow(const _float4x4* pMatrix)
    {
        for (auto& obj : m_ParticleObjects)
        {
            if (obj)
                obj->Set_ParentMatrixPointer(pMatrix); // ← 이 함수를 각 CPartObject에 구현해야 함
        }
    }
    void Set_Follow(_bool follow) { m_IsFollow = follow; }

public:
    virtual HRESULT Initialize_Prototype() override;
    virtual HRESULT Initialize(void* pArg) override;
    virtual void Priority_Update(_float fTimeDelta) override;
    virtual void Update(_float fTimeDelta) override;
    virtual void Last_Update(_float fTimeDelta) override;
    virtual HRESULT Render() override;

    virtual void Active() override;
    virtual void Deactive() override;

public:
    void Set_OffsetMatrix(_fmatrix offset) { XMStoreFloat4x4(&m_OffsetMatrix, offset); }
    void Set_BindBoneMatrix(const _float4x4* bindBoneMatrix) { m_pBindBoneMatrix = bindBoneMatrix;  }

    // 부모로부터 분리하고 위치를 고정
    void Detach_FromParentAndFixPosition();

private:
    HRESULT Ready_EffectObject(EFFECT_PRESET_DESC* pDesc);

    _bool Is_AllParticleDeactive() const;

private:
    vector<shared_ptr<CPartObject>> m_ParticleObjects;
    std::vector<_bool> m_bHasBeenActivated;
    vector<_float> m_ObjectDelay;
    _float m_fAccumulatedTime = 0.f; // 전체 경과 시간
    _bool m_bIsPlaying = false;

    _float4x4 m_CombinedWorldMatrix = {};
    const _float4x4* m_pParentWorldMatrix = { nullptr };
    const _float4x4* m_pBindBoneMatrix = { nullptr };
    _float4x4 m_OffsetMatrix = { };

    // 지원 : Animation Effect에서 따라가기 설정하기 위함
    _bool m_IsFollow = { false };

#if defined(_DEBUG) || defined(EFFECT_TOOL)
public:
    void Set_ToolMode(_bool bToolMode);
private:
    _bool m_bToolMode = false; // 툴 모드 여부
#endif

public:
    static shared_ptr<CEffectPresetObject> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    virtual shared_ptr<CGameObject> Clone(void* pArg) override;
};

END
