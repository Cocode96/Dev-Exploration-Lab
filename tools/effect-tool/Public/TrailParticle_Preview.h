#pragma once
#include "Client_Defines.h"
#include "PartObject.h"
#include <Shader.h>
#include <TrailParticle.h>
#include "Renderer.h"

BEGIN(Client)

class CTrailParticle_Preview final : public CPartObject
{
public:
    typedef struct tagTrailParticleGameObjectDesc : public PARTOBJECT_DESC
    {
        wstring szFilePath = {};        // 프리셋 파일 경로
        wstring pGameObjectName = {};   // GameObject 태그

    } TRAIL_PARTICLE_GAMEOBJECT_DESC;

private:
    CTrailParticle_Preview(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    CTrailParticle_Preview(const CTrailParticle_Preview& Prototype);
public:
    virtual ~CTrailParticle_Preview() = default;

public:
    // 기본 생명 주기 함수
    virtual HRESULT Initialize_Prototype() override;
    virtual HRESULT Initialize(void* pArg) override;
    virtual void Priority_Update(_float fTimeDelta) override;
    virtual void Update(_float fTimeDelta) override;
    virtual void Last_Update(_float fTimeDelta) override;
    virtual HRESULT Render() override;

    virtual void Active() override;

public:
    // 파티클 생성
    void Spawn_Particle(CTrailParticle::TRAIL_PARTICLE_DESC tDesc, CTrailParticle::TRAIL_COMPUTE_PASS eType, const _float4x4& vStartMatrix);

#if defined(_DEBUG) || defined(EFFECT_TOOL)
    // 인스턴스 개수 조회 (디버깅/툴용)
    _uint Get_InstanceCount();

    void Set_BloomColor(const _float4& color) { m_vBloomColor = color; }
    void Set_BloomStrength(float strength) { m_fBloomStrength = strength; }
    void Set_EmissiveStrength(float strength) { m_fEmissiveStrength = strength; }
    _float4 Get_BloomColor() const { return m_vBloomColor; }
    float Get_BloomStrength() const { return m_fBloomStrength; }
    _float Get_EmissiveStrength() const { return m_fEmissiveStrength; }
#endif

private:
    shared_ptr<CShader>         m_pShaderCom = nullptr;
    shared_ptr<CTrailParticle>  m_pTrailParticleCom = nullptr;

    _bool m_IsFollow = false;
    _bool m_bReset = false;
    WB_OIT m_tWBParams = {};

    _float4 m_vBloomColor;
    _float m_fBloomStrength;

    _float m_fEmissiveStrength = { 0.f };

    Engine::RENDERGROUP m_eRenderGroup = Engine::RENDERGROUP::RENDER_EFFECT; // 렌더링 그룹

#if defined(_DEBUG) || defined(EFFECT_TOOL)
public:
    WB_OIT Get_WBParams() { return m_tWBParams; }
    void Set_WBParams(const WB_OIT& tWBParams) { m_tWBParams = tWBParams; }
    void Set_ToolMode(_bool bToolMode) { m_bToolMode = bToolMode; }
    void Set_RenderGroup(Engine::RENDERGROUP eRenderGroup) { m_eRenderGroup = eRenderGroup; }
    Engine::RENDERGROUP Get_RenderGroup() const { return m_eRenderGroup; }
    _bool m_bToolMode = false;
#endif

private:
    HRESULT Ready_Components(TRAIL_PARTICLE_GAMEOBJECT_DESC* pDesc = nullptr, int iInstanceCount = 64);
    HRESULT Bind_ShaderResources(); // 쉐이더에 기본 값 바인딩

public:
    static shared_ptr<CTrailParticle_Preview> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    virtual shared_ptr<CGameObject> Clone(void* pArg) override;
};

END
