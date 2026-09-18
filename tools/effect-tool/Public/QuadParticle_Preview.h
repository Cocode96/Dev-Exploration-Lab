#pragma once
#include "Client_Defines.h"
#include "PartObject.h"
#include <Shader.h>
#include <QuadParticle.h>
#include <Texture.h>
#include "Renderer.h"

BEGIN(Client)

class CQuadParticle_Preview final : public CPartObject
{
public:
    typedef struct tagQuadParticleGmaeObjectDesc : public PARTOBJECT_DESC
    {
        wstring szFilePath = {};                // 파티클 프리셋 파일 경로
        wstring pGameObjectName = {};           // 게임 오브젝트 태그
        wstring ParticleComponentName = {};
        wstring ShaderComponentName = {};
        wstring TextureComponentName = {};

        _bool IsFollow = {};
    }QUAD_PARTICLE_GAMEOBJECT_DESC;

    enum QUAD_PARTICLE_SHADER_PASS {
        QUAD_PASS_UPDATE = 0,    // CS_MAIN: 일반 업데이트
        QUAD_PASS_GRAYSCALE,         // CS_SPAWN: 파티클 생성
        QUAD_PASS_GRAYSCALE_RAINBOW,
        DefaultPassWitRotation,
        GrayscaleDiscardWitRotationPass,
        RGBWithGrayscaleDiscardWitRotationPass
    };

private:
    CQuadParticle_Preview(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    CQuadParticle_Preview(const CQuadParticle_Preview& Prototype);
public:
    virtual ~CQuadParticle_Preview() = default;

public:
    virtual HRESULT Initialize_Prototype() override;
    virtual HRESULT Initialize(void* pArg) override;
    virtual void Priority_Update(_float fTimeDelta) override;
    virtual void Update(_float fTimeDelta) override;
    virtual void Last_Update(_float fTimeDelta) override;
    virtual HRESULT Render() override;

public:
    void Spawn_Particle(CQuadParticle::QUAD_PARTICLE_DESC tDesc, bool isLoop);

    //디버그용
    void Set_WBParams(const WB_OIT& tWBParams) { m_tWBParams = tWBParams; }
    _float3 Get_CurrentParticlePositions(int index);
    _uint Get_InstanceCount();
    SpriteUV Get_SpriteUV() const { return m_SpriteDesc; }
    void Set_SpriteUV(const SpriteUV& spriteUV) { m_SpriteDesc = spriteUV; }
    _uint Resize_InstanceCount(_uint iNewCount) { return m_pQuadParticleCom->Resize_InstanceCount(iNewCount); }

    // Change Component
    void Replace_TextureComponent(const wstring& prototypeTag);
    wstring Get_TexturePrototypeTag() const { return m_TextureComponentName; }

    void Set_BloomColor(const _float4& color) { m_vBloomColor = color; }
    void Set_BloomStrength(float strength) { m_fBloomStrength = strength; }
    void Set_EmissiveStrength(float strength) { m_fEmissiveStrength = strength; }

    _float4 Get_BloomColor() const { return m_vBloomColor; }
    float Get_BloomStrength() const { return m_fBloomStrength; }
    _float Get_EmissiveStrength() const { return m_fEmissiveStrength; }

    bool IsLoop() const { return m_bIsLoop; }

private:
    void Sprite_Sheet_Update(_float fTimeDelta);
    virtual void Active() override;

private:
    shared_ptr<CShader>			m_pShaderCom = { nullptr };
    shared_ptr<CTexture>			m_pTextureCom = { nullptr };
    shared_ptr<CQuadParticle>	m_pQuadParticleCom = { nullptr };

private:
    _bool m_bIsLoop = false; // true면 Spawn_Particle 호출 시 계속해서 파티클을 생성함
    _bool m_bReset = false;

    SpriteUV m_SpriteDesc = {}; // 스프라이트 UV 정보
    wstring m_TextureComponentName = {};

    CQuadParticle::QUAD_PARTICLE_DESC m_tQuadDesc = {}; // 파티클 속성 정보


    QUAD_PARTICLE_SHADER_PASS m_eShaderPass = QUAD_PASS_UPDATE; // 현재 렌더링 패스

    WB_OIT m_tWBParams = {};


    _bool m_IsFollow = { false };

    _float4 m_vBloomColor;
    _float m_fBloomStrength;

    _float m_fEmissiveStrength = { 0.f };

    Engine::RENDERGROUP m_eRenderGroup = Engine::RENDER_EFFECT; // 렌더링 그룹\

    CQuadParticle::QUAD_PARTICLE_VERTEX_TYPE m_eVertexType = CQuadParticle::QUAD_PARTICLE_VERTEX_TYPE::SINGLE;

    _float m_bUseLifeTime = false; // 생명 시간 사용 여부
    _float m_fLifeTime = 0.f; // 전체 생명 시간
    _float m_fElapsedTime = 0.f; // 경과 시간

#if defined(_DEBUG) || defined(EFFECT_TOOL)
public:
    WB_OIT Get_WBParams() { return m_tWBParams; }
    _uint Get_NumSRVs() const { return m_pTextureCom->Get_NumSRVs(); }
    ComPtr<ID3D11ShaderResourceView> Get_SRV(int iIndex) const { return m_pTextureCom->Get_SRV(iIndex); }
    QUAD_PARTICLE_SHADER_PASS Get_ShaderPass() const { return m_eShaderPass; }
    void Set_ShaderPass(QUAD_PARTICLE_SHADER_PASS eShaderPass) { m_eShaderPass = eShaderPass; }
    void Set_ToolMode(_bool bToolMode) { m_bToolMode = bToolMode; }
    void Set_RenderGroup(Engine::RENDERGROUP eRenderGroup) { m_eRenderGroup = eRenderGroup; }
    Engine::RENDERGROUP Get_RenderGroup() const { return m_eRenderGroup; }
    _bool m_bToolMode = false;
    _bool m_bToolModeActive = true;

    CQuadParticle::QUAD_PARTICLE_VERTEX_TYPE Get_VertexType() { return m_eVertexType; }
    void Set_VertexType(CQuadParticle::QUAD_PARTICLE_VERTEX_TYPE eType);

    void Set_UseLifeTime(_bool bUseLifeTime) { m_bUseLifeTime = bUseLifeTime; }
    _bool Get_UseLifeTime() const { return m_bUseLifeTime; }

    void Set_LifeTime(_float fLifeTime) { m_fLifeTime = fLifeTime; }
    _float Get_LifeTime() const { return m_fLifeTime; }
#endif

private:
    HRESULT Ready_Components(QUAD_PARTICLE_GAMEOBJECT_DESC* pDesc = nullptr, int iInstanceCount = 100);
    HRESULT Bind_ShaderResources();

public:
    static shared_ptr<CQuadParticle_Preview> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    virtual shared_ptr<CGameObject> Clone(void* pArg) override;
};

END
