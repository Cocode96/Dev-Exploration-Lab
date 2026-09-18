#pragma once
#include "Client_Defines.h"
#include "GameObject.h"
#include <Shader.h>
#include <Model.h>
#include "Texture.h"
#include "TextureUVEffectTrack.h"
#include "MeshEffectTrack.h"
#include "TrailParticle.h"
#include "Renderer.h"

BEGIN(Client)

class CMeshEffect_Preview : public CPartObject
{
public:
    enum MESH_EFFECT_PASS : _uint
    {
        DEFAULT = 0,
        COLOR_BLEND = 1,
        FADE_OUT = 2,
        COLOR_BLEND_FADE_OUT = 3,
        Aurora = 4,
        DEFAULT_CLAMP = 5,
        COLOR_BLEND_CLAMP = 6
    };

    typedef struct tagMeshEffectDesc : public CPartObject::PARTOBJECT_DESC
    {
        wstring szFilePath = {};
        wstring pGameObjectName = {};
        wstring ParticleComponentName = {};
        wstring ModelComponentName = {};
        vector<wstring> AdditionalModelComponentName = {}; // 툴에서 텍스처 교체용 프로토타입 태그

        // 메쉬당 여러 텍스처를 지원하도록 수정
        vector<vector<wstring>> TextureComponentNamePerMesh = {};
        vector<TransformKeyframe> TransformKeyframes = {};
        vector<vector<TransformKeyframe>> ChildTransformKeyframes = {}; // 각 메쉬에 대한 Transform 키프레임들
        vector<vector<vector<UVKeyframe>>> UVKeyframesPerMesh = {};

        float fTrackSpeed = 1.f;
        _bool IsFollow = {};
    } MESH_EFFECT_DESC;

    struct TrailUnit
    {
        shared_ptr<CTrailParticle> trail = {};
        _uint followMeshIdx = 0;
        _float4x4 combinedMatrix = {};
        _float4 vBloomColor = _float4(1.f, 1.f, 1.f, 1.f);  // 기본 흰색
        float fBloomStrength = { 0.f };                         // 기본 세기 0 (비활성)
        CTrailParticle::TRAIL_PARTICLE_DESC desc = {};
    };

public:
#if defined(_DEBUG) || defined(EFFECT_TOOL)
    void Set_ShaderPass(MESH_EFFECT_PASS ePass)
    {
        m_eCurrentPass = ePass;
    }
    void Set_GradientColors(_uint meshIdx, const _float3& brightColor, const _float3& darkColor)
    {
        if (meshIdx >= m_vecGradientBrightColorPerMesh.size())
        {
            m_vecGradientBrightColorPerMesh.resize(meshIdx + 1, _float3(1.f, 0.f, 0.f)); // default red
            m_vecGradientDarkColorPerMesh.resize(meshIdx + 1, _float3(0.f, 0.f, 0.f));   // default black
        }

        m_vecGradientBrightColorPerMesh[meshIdx] = brightColor;
        m_vecGradientDarkColorPerMesh[meshIdx] = darkColor;
    }

    MESH_EFFECT_PASS Get_ShaderPass() const { return m_eCurrentPass; }
    _float3 Get_GradientBrightColor(_uint meshIdx) const
    {
        return (meshIdx < m_vecGradientBrightColorPerMesh.size()) ? m_vecGradientBrightColorPerMesh[meshIdx] : _float3(1.f, 0.f, 0.f);
    }

    _float3 Get_GradientDarkColor(_uint meshIdx) const
    {
        return (meshIdx < m_vecGradientDarkColorPerMesh.size()) ? m_vecGradientDarkColorPerMesh[meshIdx] : _float3(0.f, 0.f, 0.f);
    }

    vector<_float3> Get_GradientBrightColors() const { return m_vecGradientBrightColorPerMesh; }
    vector<_float3> Get_GradientDarkColors() const { return m_vecGradientDarkColorPerMesh; }

    const std::vector<std::shared_ptr<CModel>>& Get_AdditionalModelUnits() const { return m_AdditionalModelUnits; };
    const std::vector<std::wstring>& Get_AdditionalModelTags() const { return m_AdditionalModelTags; }

    vector<_float4> Get_AllBloomColors() const { return m_vecBloomColorPerMesh; }
    vector<float> Get_AllBloomStrengths() const { return m_vecBloomStrengthPerMesh; }
    vector<float> Get_AllEmissiveStrengths() const { return m_vecEmissiveStrengthPerMesh; }

    const vector<TrailUnit>& Get_TrailUnits() { return m_vecTrailUnits; }

    _bool IsLoop() const { return m_bIsLoop; }

    _uint Get_BaseModelMeshCount() const
    {
        return m_pModelCom ? m_pModelCom->Get_NumMeshes() : 0;
    }

    void Remove_AdditionalModelUnit(_uint additionalIdx)
    {
        if (additionalIdx >= m_AdditionalModelUnits.size()) return;

        // 제거 대상 모델의 메시 수 계산
        _uint removedMeshCount = m_AdditionalModelUnits[additionalIdx]->Get_NumMeshes();

        // 모델 제거
        m_AdditionalModelUnits.erase(m_AdditionalModelUnits.begin() + additionalIdx);
        m_AdditionalModelTags.erase(m_AdditionalModelTags.begin() + additionalIdx);

        // 후방에서 메시 수만큼 요소 제거
        auto erase_from_back = [&](auto& vec) {
            if (vec.size() >= removedMeshCount)
                vec.erase(vec.end() - removedMeshCount, vec.end());
            };

        erase_from_back(m_vecTexturesPerMesh);
        erase_from_back(m_TextureComponentName);
        erase_from_back(m_vecUVTracksPerMesh);
        erase_from_back(m_vecBloomColorPerMesh);
        erase_from_back(m_vecBloomStrengthPerMesh);
        erase_from_back(m_vecEmissiveStrengthPerMesh);
        erase_from_back(m_vecGradientBrightColorPerMesh);
        erase_from_back(m_vecGradientDarkColorPerMesh);

        // trail 정리
        CleanUp_InvalidTrails();
    }

    void Set_RenderGroup(Engine::RENDERGROUP eRenderGroup) { m_eRenderGroup = eRenderGroup; }
    Engine::RENDERGROUP Get_RenderGroup() const { return m_eRenderGroup; }
    void Clear_AllModelUnits()
    {
        m_AdditionalModelUnits.clear();
        m_AdditionalModelTags.clear();
        const _uint meshCount = m_pModelCom->Get_NumMeshes();

        // 텍스처 슬롯 잘라내기
        if (m_vecTexturesPerMesh.size() > meshCount)
            m_vecTexturesPerMesh.resize(meshCount);

        // UV 트랙 잘라내기
        if (m_vecUVTracksPerMesh.size() > meshCount)
            m_vecUVTracksPerMesh.resize(meshCount);

        // Gradient 색상 잘라내기
        if (m_vecGradientBrightColorPerMesh.size() > meshCount)
            m_vecGradientBrightColorPerMesh.resize(meshCount);
        if (m_vecGradientDarkColorPerMesh.size() > meshCount)
            m_vecGradientDarkColorPerMesh.resize(meshCount);

        m_pMeshEffectTrack->Resize_ChildTracks(static_cast<_uint>(m_AdditionalModelUnits.size()));
    }
#endif

    void Set_Loop(_bool isLoop) { m_bIsLoop = isLoop; }

private:
    CMeshEffect_Preview(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    CMeshEffect_Preview(const CMeshEffect_Preview& Prototype);
public:
    virtual ~CMeshEffect_Preview();

public:
    virtual HRESULT Initialize_Prototype() override;
    virtual HRESULT Initialize(void* pArg) override;
    virtual void Priority_Update(_float fTimeDelta) override;
    virtual void Update(_float fTimeDelta) override;
    virtual void Last_Update(_float fTimeDelta) override;
    virtual HRESULT Render() override;
    virtual void Active() override;

public:
    HRESULT Add_AdditionalModelUnit(const wstring& modelTag);
    shared_ptr<CMeshEffectTrack> Get_MeshEffectTrack() const;
    void Replace_MeshEffectKeyframes(const std::vector<TransformKeyframe>& keys);
    void Replace_Texture(_uint meshIdx, _uint texIdx, const wstring& texTag);
    void Replace_Model(const wstring& modelTag);
    shared_ptr<CTextureUVEffectTrack> Get_UVTrack(_uint meshIdx, _uint texIdx) const;
    void Replace_UVKeyframes(_uint meshIdx, _uint texIdx, const std::vector<UVKeyframe>& keys);
    std::vector<std::vector<std::wstring>> Get_TextureComponentNames() const { return m_TextureComponentName; };
    wstring Get_ModelComponentName() const { return m_ModelComponentName; }
    vector<vector<vector<UVKeyframe>>> Get_AllUVKeyframes() const;
    _uint Get_TextureCount(_uint meshIdx) const;
    wstring Get_TextureTag(_uint meshIdx, _uint texIdx) const;
    void Add_EmptyTextureSlot(_uint meshIdx);
    void Remove_TextureSlot(_uint meshIdx, _uint texIdx);


    void Reset_All_For_Tool();
    void Set_BloomColor(_uint meshIdx, const _float4& color);
    void Set_BloomStrength(_uint meshIdx, float strength);
    void Set_EmissiveStrength(_uint meshIdx, _float strength);
    _float4 Get_BloomColor(_uint meshIdx) const;
    float Get_BloomStrength(_uint meshIdx) const;
    _float Get_EmissiveStrength(_uint meshIdx) const;
    void CleanUp_InvalidTrails();
    void Remove_TrailEffect(_uint meshIdx);

    void Add_TrailEffect(const TrailUnit& unit);
    _uint Get_NumMeshes() const;
    void Respawn();

private:
    HRESULT LoadPresetFromJSON(const wstring& filePath, MESH_EFFECT_DESC* pDesc);

private:
    shared_ptr<CModel>                m_pModelCom = { nullptr };
    vector<shared_ptr<CModel>>       m_AdditionalModelUnits = {};

    shared_ptr<CShader>              m_pShaderCom = { nullptr };
    shared_ptr<CShader>              m_pTrailShaderCom = { nullptr };

    shared_ptr<CMeshEffectTrack>     m_pMeshEffectTrack = { nullptr };

    vector<vector<shared_ptr<CTexture>>>              m_vecTexturesPerMesh = {};
    vector<vector<shared_ptr<CTextureUVEffectTrack>>> m_vecUVTracksPerMesh = {};
    vector<vector<wstring>>                           m_TextureComponentName = {};

    vector<_float4>                  m_vecBloomColorPerMesh = {};
    vector<_float>                   m_vecBloomStrengthPerMesh = {};

    vector<_float>                   m_vecEmissiveStrengthPerMesh = { 0.f };

    vector<_float3>                  m_vecGradientBrightColorPerMesh = {};
    vector<_float3>                  m_vecGradientDarkColorPerMesh = {};

    vector<TrailUnit>                m_vecTrailUnits = {};

    vector<wstring>                  m_AdditionalModelTags = {};

    wstring                          m_ModelComponentName = {};
    MESH_EFFECT_PASS                 m_eCurrentPass = { MESH_EFFECT_PASS::DEFAULT };
    WB_OIT                           m_tWBParams = {};
    _bool                            m_bIsLoop = { false };
    _bool                            m_IsFollow = { false };

    Engine::RENDERGROUP m_eRenderGroup = Engine::RENDERGROUP::RENDER_EFFECT; // 렌더링 그룹

public:
    WB_OIT Get_WBParams() { return m_tWBParams; }
    void Set_WBParams(const WB_OIT& tWBParams) { m_tWBParams = tWBParams; }
    void Set_ToolMode(_bool bToolMode) { m_bToolMode = bToolMode; }
    _bool m_bToolMode = { false };

private:
    HRESULT Ready_Components(MESH_EFFECT_DESC* pDesc = nullptr);
    HRESULT Bind_ShaderResources(_int meshIndex);

public:
    static shared_ptr<CMeshEffect_Preview> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    virtual shared_ptr<CGameObject> Clone(void* pArg) override;
};

END
