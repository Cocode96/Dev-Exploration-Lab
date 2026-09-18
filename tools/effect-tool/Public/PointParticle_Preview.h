#pragma once
#include "Client_Defines.h"
#include "PartObject.h"
#include <Shader.h>
#include <PointParticle.h>
#include <Texture.h>
#include "Engine_Defines.h"

BEGIN(Client)

class CPointParticle_Preview final : public CPartObject
{
public:
    typedef struct tagPointParticleGmaeObjectDesc : public PARTOBJECT_DESC
    {
        wstring szFilePath = {};                // 파티클 프리셋 파일 경로
        wstring pGameObjectName = {};           // 게임 오브젝트 태그
        wstring ParticleComponentName = {};
        wstring ShaderComponentName = {};
        wstring TextureComponentName = {};

        _bool IsFollow = {};
    }POINT_PARTICLE_GAMEOBJECT_DESC;

    enum POINT_PARTICLE_SHADER_PASS
    {
        POINT_PASS_UPDATE = 0,    // CS_MAIN: 일반 업데이트
        POINT_PASS_GRAYSCALE,         // CS_SPAWN: 파티클 생성
        POINT_PASS_GRAYSCALE_RAINBOW,
        POINT_PASS_YAXIS_BILLBORD,
        POINT_PASS_YAxisBillboardGrayscaleDiscard,
        POINT_PASS_YAxisBillboardRGBWithGrayscaleDiscard,
        POINT_PASS_OrthoBillboard,
        POINT_PASS_OrthoBillboardGrayscaleDiscard,
        POINT_PASS_OrthoBillboardWithGrayscaleDiscard,
        POINT_PASS_OrthoBillboardNoParentPass,
        POINT_PASS_OrthoBillboardGrayscaleDiscardNoParentPass,
        POINT_PASS_OrthoBillboardWithGrayscaleDiscardNoParentPass
    };

private:
    CPointParticle_Preview(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    CPointParticle_Preview(const CPointParticle_Preview& Prototype);
public:
    virtual ~CPointParticle_Preview() = default;

public:
    virtual HRESULT Initialize_Prototype() override;
    virtual HRESULT Initialize(void* pArg) override;
    virtual void Priority_Update(_float fTimeDelta) override;
    virtual void Update(_float fTimeDelta) override;
    virtual void Last_Update(_float fTimeDelta) override;
    virtual HRESULT Render() override;

#if defined(_DEBUG) || defined(EFFECT_TOOL)
public:
    void Spawn_Particle(CPointParticle::POINT_PARTICLE_DESC tDesc, bool isLoop);

    //디버그용
    _float3 Get_CurrentParticlePositions(int index);
    _uint Get_InstanceCount();
    SpriteUV Get_SpriteUV() const { return m_SpriteDesc; }
    void Set_SpriteUV(const SpriteUV& spriteUV);
    _uint Resize_InstanceCount(_uint iNewCount) { return m_pPointParticleCom->Resize_InstanceCount(iNewCount); }

    // Change Component
    void Replace_TextureComponent(const wstring& prototypeTag);
    wstring Get_TexturePrototypeTag() const;

    void Set_BloomColor(const _float4& color) { m_vBloomColor = color; }
    void Set_BloomStrength(float strength) { m_fBloomStrength = strength; }
    void Set_EmissiveStrength(float strength) { m_fEmissiveStrength = strength; }
    _float4 Get_BloomColor() const { return m_vBloomColor; }
    float Get_BloomStrength() const { return m_fBloomStrength; }
    _float Get_EmissiveStrength() const { return m_fEmissiveStrength; }
    void Set_RenderGroup(Engine::RENDERGROUP eRenderGroup) { m_eRenderGroup = eRenderGroup; }
    Engine::RENDERGROUP Get_RenderGroup() const { return m_eRenderGroup; }
    void Set_UseOrthoProjection(_bool bUseOrtho) { m_bUseOrthoProjection = bUseOrtho; }
    _bool Get_UseOrthoProjection() const { return m_bUseOrthoProjection; }

    _bool IsLoop() const { return m_bIsLoop; }

    void Set_UseLifeTime(_bool bUseLifeTime) { m_bUseLifeTime = bUseLifeTime; }
    _bool Get_UseLifeTime() const { return m_bUseLifeTime; }

    void Set_LifeTime(_float fLifeTime) { m_fLifeTime = fLifeTime; }
    _float Get_LifeTime() const { return m_fLifeTime; }
#else

private:
    void Spawn_Particle(CPointParticle::POINT_PARTICLE_DESC tDesc, bool isLoop);
    void Set_SpriteUV(const SpriteUV& spriteUV);

#endif // DEBUG

private:
    void Sprite_Sheet_Update(_float fTimeDelta);
    virtual void Active() override;

private:
    shared_ptr<CShader>			m_pShaderCom = { nullptr };
    shared_ptr<CTexture>			m_pTextureCom = { nullptr };
    shared_ptr<CPointParticle>	m_pPointParticleCom = { nullptr };

private:
    _bool m_bUseOrthoProjection = { false };
    _bool m_IsFollow = { false };
    _bool m_bIsLoop = false; // true면 Spawn_Particle 호출 시 계속해서 파티클을 생성함
    POINT_PARTICLE_SHADER_PASS m_eShaderPass = POINT_PASS_UPDATE; // 현재 셰이더 패스
    WB_OIT m_tWBParams = {};

    _float4 m_vBloomColor = {};
    _float m_fBloomStrength = {};

    _float m_fEmissiveStrength = { 0.f };

    SpriteUV m_SpriteDesc = {}; // 스프라이트 UV 정보

    wstring m_TextureComponentName = {};

    CPointParticle::POINT_PARTICLE_DESC m_tPointDesc{};

    Engine::RENDERGROUP m_eRenderGroup = Engine::RENDERGROUP::RENDER_EFFECT; // 렌더링 그룹

    _float m_bUseLifeTime = false; // 생명 시간 사용 여부
    _float m_fLifeTime = 0.f; // 전체 생명 시간
    _float m_fElapsedTime = 0.f; // 경과 시간

#if defined(_DEBUG) || defined(EFFECT_TOOL)
public:
    WB_OIT Get_WBParams() { return m_tWBParams; }
    _uint Get_NumSRVs() const { return m_pTextureCom->Get_NumSRVs(); }
    ComPtr<ID3D11ShaderResourceView> Get_SRV(int iIndex) const { return m_pTextureCom->Get_SRV(iIndex); }
    POINT_PARTICLE_SHADER_PASS Get_ShaderPass() const { return m_eShaderPass; }
    void Set_ShaderPass(POINT_PARTICLE_SHADER_PASS eShaderPass) { m_eShaderPass = eShaderPass; }
    void Set_ToolMode(_bool bToolMode) { m_bToolMode = bToolMode; }
    _bool m_bToolMode = false;
    _bool m_bToolModeActive = true;
#endif
    void Set_WBParams(const WB_OIT& tWBParams) { m_tWBParams = tWBParams; }

private:
    HRESULT Ready_Components(POINT_PARTICLE_GAMEOBJECT_DESC* pDesc = nullptr, int iInstanceCount = 100);
    HRESULT Bind_ShaderResources();

public:
    static shared_ptr<CPointParticle_Preview> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    virtual shared_ptr<CGameObject> Clone(void* pArg) override;
};

END
