#include "MeshEffect_Preview.h"
#include "GameInstance.h"
#include "Json_Manager.h"

CMeshEffect_Preview::CMeshEffect_Preview(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CPartObject{ pDevice, pContext }
{
}

CMeshEffect_Preview::CMeshEffect_Preview(const CMeshEffect_Preview& Prototype)
    : CPartObject{ Prototype }
{
}

CMeshEffect_Preview::~CMeshEffect_Preview()
{
}

HRESULT CMeshEffect_Preview::Initialize_Prototype()
{

    return S_OK;
}

HRESULT CMeshEffect_Preview::Initialize(void* pArg)
{
    MESH_EFFECT_DESC pDesc = {};

    if (nullptr == pArg)
    {
        // 기본 세팅
        pDesc.pGameObjectTag = L"MeshEffect_Preview";
        pDesc.ModelComponentName = L"Prototype_Component_EffectModel_BardTripleStroke_nonAnim";
        pDesc.TextureComponentNamePerMesh = { { L"Prototype_Component_Texture_Snow" } };

        if (FAILED(__super::Initialize(&pDesc)))
            return E_FAIL;

        if (FAILED(Ready_Components(&pDesc)))
            return E_FAIL;
    }
    else
    {
        pDesc = *static_cast<MESH_EFFECT_DESC*>(pArg);

        if (!pDesc.szFilePath.empty())
        {
            if (FAILED(LoadPresetFromJSON(pDesc.szFilePath, &pDesc)))
            {
                m_pGameInstance->Add_DebugMessage("Failed to load preset JSON from file path.");
                return E_FAIL;
            }
        }

        if (FAILED(__super::Initialize(&pDesc)))
            return E_FAIL;

        if (FAILED(Ready_Components(&pDesc)))
            return E_FAIL;

        m_pMeshEffectTrack->Set_Speed(pDesc.fTrackSpeed);
        m_IsFollow = pDesc.IsFollow;

        // 모든 UVTrack에도 동일하게 적용
        for (auto& mesh : m_vecUVTracksPerMesh)
        {
            for (auto& uvTrack : mesh)
            {
                if (uvTrack)
                    uvTrack->Set_Speed(pDesc.fTrackSpeed);
            }
        }

        for (_uint meshIdx = 0; meshIdx < pDesc.ChildTransformKeyframes.size(); ++meshIdx)
        {
            const auto& keys = pDesc.ChildTransformKeyframes[meshIdx];
            if (!keys.empty())
            {
                m_pMeshEffectTrack->Create_ChildTransform(meshIdx);
                m_pMeshEffectTrack->Set_ChildKeyframes(meshIdx, keys);
            }
        }
    }

    return S_OK;
}

void CMeshEffect_Preview::Priority_Update(_float fTimeDelta)
{
#if defined(_DEBUG) || defined(EFFECT_TOOL)
    bool isFinished = true;
    for (auto& uvTracks : m_vecUVTracksPerMesh)
    {
        for (auto& track : uvTracks)
            isFinished &= track->Is_Finished(); // 전부 끝나야 true
    }

    if (m_pMeshEffectTrack && m_pMeshEffectTrack->Is_Finished() && isFinished)
    {
        if (m_bIsLoop)
            Respawn();
        else
            Set_Active(false);
    }
#else
    bool isFinished = true;
    for (auto& uvTracks : m_vecUVTracksPerMesh)
    {
        for (auto& track : uvTracks)
            isFinished &= track->Is_Finished(); // 전부 끝나야 true
    }

    if (m_pMeshEffectTrack && m_pMeshEffectTrack->Is_Finished() && isFinished)
    {
        if (m_bIsLoop)
            Respawn();
        else
            Set_Active(false);
    }
#endif

    // Transform 애니메이션 시간 업데이트
    if (m_pMeshEffectTrack)
        m_pMeshEffectTrack->Update_Track(fTimeDelta);

    // 각 UV 트랙 시간 업데이트
    for (auto& uvTracks : m_vecUVTracksPerMesh)
    {
        for (auto& track : uvTracks)
            track->Update_Track(fTimeDelta);
    }
}

void CMeshEffect_Preview::Update(_float fTimeDelta)
{
    // 트랜스폼에 애니메이션 결과 적용
    if (m_pMeshEffectTrack)
    {
        m_pMeshEffectTrack->ApplyToTransform(m_pTransformCom);
        m_pMeshEffectTrack->ApplyToChildTransforms(m_pTransformCom);
    }
}

void CMeshEffect_Preview::Last_Update(_float fTimeDelta)
{
    if (m_pParentWorldMatrix != nullptr)
        XMStoreFloat4x4(&m_CombinedWorldMatrix, XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrix_Ptr()) * XMLoadFloat4x4(m_pParentWorldMatrix));

    for (auto& unit : m_vecTrailUnits)
    {
        if (!unit.trail) continue;

        _float4x4 world;
        XMStoreFloat4x4(&world, XMMatrixIdentity());

        if (unit.followMeshIdx >= 0 &&
            m_pMeshEffectTrack &&
            m_pMeshEffectTrack->Has_ChildTransform(unit.followMeshIdx))
        {
            world = *m_pMeshEffectTrack->Get_ChildTransform(unit.followMeshIdx)->Get_WorldMatrix_Ptr();
        }
        else if (m_pTransformCom)
        {
            world = *m_pTransformCom->Get_WorldMatrix_Ptr();
        }

        if (m_pParentWorldMatrix)
        {
            XMStoreFloat4x4(&unit.combinedMatrix,
                XMLoadFloat4x4(&world) * XMLoadFloat4x4(m_pParentWorldMatrix));
        }
        else
        {
            unit.combinedMatrix = world;
        }

        unit.trail->Compute_Update(fTimeDelta, unit.combinedMatrix);
    }

    auto self = dynamic_pointer_cast<CMeshEffect_Preview>(shared_from_this());
    if (FAILED(m_pGameInstance->Add_RenderObject(Engine::RENDERGROUP::RENDER_EFFECT, self)))
        return;
}

HRESULT CMeshEffect_Preview::Render()
{
#define MAX_UV_TRACKS 4

    _float2 offsets[MAX_UV_TRACKS] = {};
    _float2 scales[MAX_UV_TRACKS] = {};
    _float  rotations[MAX_UV_TRACKS] = {};
    _bool   useAnim[MAX_UV_TRACKS] = {};

    _uint totalMeshes = Get_NumMeshes();

    for (_uint globalMeshIdx = 0; globalMeshIdx < totalMeshes; ++globalMeshIdx)
    {
        // Shader 준비
        if (FAILED(Bind_ShaderResources(globalMeshIdx)))
            return E_FAIL;

        if (globalMeshIdx >= m_vecTexturesPerMesh.size() || globalMeshIdx >= m_vecUVTracksPerMesh.size())
            continue;

        auto& textures = m_vecTexturesPerMesh[globalMeshIdx];
        auto& uvTracks = m_vecUVTracksPerMesh[globalMeshIdx];

        const _uint texCount = static_cast<_uint>(textures.size());

        for (_uint texIdx = 0; texIdx < texCount && texIdx < MAX_UV_TRACKS; ++texIdx)
        {
            if (!textures[texIdx])
                continue;

            // UV 트랙 존재 여부 체크
            if (uvTracks[texIdx])
            {
                uvTracks[texIdx]->EvaluateCurrentUV(rotations[texIdx], scales[texIdx], offsets[texIdx]);
                useAnim[texIdx] = true;
            }
            else
            {
                offsets[texIdx] = { 0.f, 0.f };
                scales[texIdx] = { 1.f, 1.f };
                rotations[texIdx] = 0.f;
                useAnim[texIdx] = false;
            }

            // 텍스처 바인딩
            string texVarName = "g_Texture" + std::to_string(texIdx);
            if (FAILED(textures[texIdx]->Bind_ShaderResource(m_pShaderCom, texVarName.c_str(), 0)))
            {
                m_pGameInstance->Add_DebugMessage("Failed to bind texture: " + To_String(m_TextureComponentName[globalMeshIdx][texIdx]));
                return E_FAIL;
            }
        }

        for (_uint slotIdx = texCount; slotIdx < MAX_UV_TRACKS; ++slotIdx)
        {
            ID3D11ShaderResourceView* nullSRV[1] = { nullptr };
            m_pContext->PSSetShaderResources(slotIdx, 1, nullSRV);
        }
        // UVOffset
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UVOffset0", &offsets[0], sizeof(_float2))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UVOffset0");
            return E_FAIL;
        }
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UVOffset1", &offsets[1], sizeof(_float2))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UVOffset1");
            return E_FAIL;
        }
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UVOffset2", &offsets[2], sizeof(_float2))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UVOffset2");
            return E_FAIL;
        }
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UVOffset3", &offsets[3], sizeof(_float2))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UVOffset3");
            return E_FAIL;
        }

        // UVScale
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UVScale0", &scales[0], sizeof(_float2))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UVScale0");
            return E_FAIL;
        }
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UVScale1", &scales[1], sizeof(_float2))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UVScale1");
            return E_FAIL;
        }
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UVScale2", &scales[2], sizeof(_float2))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UVScale2");
            return E_FAIL;
        }
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UVScale3", &scales[3], sizeof(_float2))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UVScale3");
            return E_FAIL;
        }

        // UVRotation
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UVRotation0", &rotations[0], sizeof(_float))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UVRotation0");
            return E_FAIL;
        }
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UVRotation1", &rotations[1], sizeof(_float))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UVRotation1");
            return E_FAIL;
        }
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UVRotation2", &rotations[2], sizeof(_float))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UVRotation2");
            return E_FAIL;
        }
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UVRotation3", &rotations[3], sizeof(_float))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UVRotation3");
            return E_FAIL;
        }

        // UseAnimatedUV (bool → int 형식 권장)
        int animFlags[4] = {
            useAnim[0] ? 1 : 0,
            useAnim[1] ? 1 : 0,
            useAnim[2] ? 1 : 0,
            useAnim[3] ? 1 : 0
        };

        if (FAILED(m_pShaderCom->Bind_RawValue("g_UseAnimatedUV0", &animFlags[0], sizeof(int))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UseAnimatedUV0");
            return E_FAIL;
        }
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UseAnimatedUV1", &animFlags[1], sizeof(int))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UseAnimatedUV1");
            return E_FAIL;
        }
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UseAnimatedUV2", &animFlags[2], sizeof(int))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UseAnimatedUV2");
            return E_FAIL;
        }
        if (FAILED(m_pShaderCom->Bind_RawValue("g_UseAnimatedUV3", &animFlags[3], sizeof(int))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_UseAnimatedUV3");
            return E_FAIL;
        }

        if (m_eCurrentPass == FADE_OUT || m_eCurrentPass == COLOR_BLEND_FADE_OUT)
        {
            float trackTime;
            float duration;
            m_pMeshEffectTrack->Get_CurrentTrackPosition(trackTime);
            m_pMeshEffectTrack->Get_Duration(duration);

            float fade = 1.0f;

            float fadeTime = 0.3f; // 마지막 0.3초만 페이드 구간

            if (duration > 0.f && trackTime >= duration - fadeTime)
            {
                float t = Clamp((trackTime - (duration - fadeTime)) / fadeTime, 0.0f, 1.0f);
                fade = 1.0f - t; // 1 → 0
            }

            if (FAILED(m_pShaderCom->Bind_RawValue("g_AlphaFade", &fade, sizeof(float))))
            {
                m_pGameInstance->Add_DebugMessage("Failed to bind g_AlphaFade");
                return E_FAIL;
            }
        }
        else
        {
            _float alpah = m_pMeshEffectTrack->EvaluateAlpha();
            if (FAILED(m_pShaderCom->Bind_RawValue("g_AlphaFade", &alpah, sizeof(float))))
            {
                m_pGameInstance->Add_DebugMessage("Failed to bind g_AlphaFade");
                return E_FAIL;
            }
        }


        _float4 bloomColor = (globalMeshIdx < m_vecBloomColorPerMesh.size()) ? m_vecBloomColorPerMesh[globalMeshIdx] : _float4(1.f, 1.f, 1.f, 1.f);
        if (FAILED(m_pShaderCom->Bind_RawValue("g_BloomColor", &bloomColor, sizeof(_float4))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind bloomColor");
            return E_FAIL;
        }

        float bloomStrength = (globalMeshIdx < m_vecBloomStrengthPerMesh.size()) ? m_vecBloomStrengthPerMesh[globalMeshIdx] : 0.f;
        if (FAILED(m_pShaderCom->Bind_RawValue("g_BloomStrength", &bloomStrength, sizeof(_float))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind bloomStrength");
            return E_FAIL;
        }

        float emissiveStrength = (globalMeshIdx < m_vecEmissiveStrengthPerMesh.size()) ? m_vecEmissiveStrengthPerMesh[globalMeshIdx] : 0.f;
        if (FAILED(m_pShaderCom->Bind_RawValue("g_EmissiveStrength", &emissiveStrength, sizeof(_float))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind emissiveStrength");
            return E_FAIL;
        }

        _uint iPassIndex = static_cast<_uint>(m_eCurrentPass);
        if (FAILED(m_pShaderCom->Begin(iPassIndex)))
        {
            m_pGameInstance->Add_DebugMessage("Failed to begin shader pass: " + std::to_string(iPassIndex));
            return E_FAIL;
        }

        // 메쉬 렌더링
        _uint runningIdx = 0;
        if (m_pModelCom && globalMeshIdx < m_pModelCom->Get_NumMeshes())
        {
            m_pModelCom->Render(globalMeshIdx);
        }
        else
        {
            runningIdx = m_pModelCom ? m_pModelCom->Get_NumMeshes() : 0;
            for (auto& model : m_AdditionalModelUnits)
            {
                _uint meshCount = model->Get_NumMeshes();
                if (globalMeshIdx < runningIdx + meshCount)
                {
                    model->Render(globalMeshIdx - runningIdx); // local index 계산
                    break;
                }
                runningIdx += meshCount;
            }
        }
    }

    // Trail 렌더링
    for (auto& unit : m_vecTrailUnits)
    {
        if (!unit.trail) continue;

        // 셰이더 바인딩
        _float alpah = m_pMeshEffectTrack->EvaluateAlpha();
        if (FAILED(m_pTrailShaderCom->Bind_RawValue("g_FadeAlpha", &alpah, sizeof(float))))
            return E_FAIL;

        if (FAILED(m_pTrailShaderCom->Bind_Matrix("g_WorldMatrix", &unit.combinedMatrix)))
            continue;

        if (FAILED(m_pTrailShaderCom->Bind_Matrix("g_ViewMatrix", m_pGameInstance->Get_Transform_Float4x4(CPipeLine::D3DTS_VIEW))))
            continue;

        if (FAILED(m_pTrailShaderCom->Bind_Matrix("g_ProjMatrix", m_pGameInstance->Get_Transform_Float4x4(CPipeLine::D3DTS_PROJ))))
            continue;

        if (FAILED(m_pTrailShaderCom->Bind_RawValue("g_BloomColor", &unit.vBloomColor, sizeof(_float4))))
            continue;

        if (FAILED(m_pTrailShaderCom->Bind_RawValue("g_BloomStrength", &unit.fBloomStrength, sizeof(float))))
            continue;

        // Trail용 SRV 바인딩
        if (FAILED(unit.trail->Bind_SRV(m_pTrailShaderCom)))
            continue;

        // Pass 시작
        if (FAILED(m_pTrailShaderCom->Begin(0))) // 필요 시 트레일 전용 Pass 설정
            continue;

        // 실제 트레일 렌더링
        unit.trail->Render();
    }

    return S_OK;
}

void CMeshEffect_Preview::Active()
{
    if (m_pParentWorldMatrix != nullptr)
        XMStoreFloat4x4(&m_CombinedWorldMatrix, XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrix_Ptr()) * XMLoadFloat4x4(m_pParentWorldMatrix));

    Respawn();
}

HRESULT CMeshEffect_Preview::Add_AdditionalModelUnit(const wstring& modelTag)
{
    auto model = static_pointer_cast<CModel>(
        m_pGameInstance->Clone_Prototype(PROTOTYPE::PROTOTYPE_COMPONENT, LEVEL_STATIC, modelTag.c_str(), nullptr));

    if (!model)
    {
        m_pGameInstance->Add_DebugMessage("[Add_AdditionalModel] Failed to add model: " + To_String(modelTag));
        return E_FAIL;

    }

    _uint baseMeshCount = m_pModelCom ? m_pModelCom->Get_NumMeshes() : 0;
    _uint totalMeshCount = baseMeshCount;

    for (const auto& m : m_AdditionalModelUnits)
        totalMeshCount += m->Get_NumMeshes();

    _uint addedMeshCount = model->Get_NumMeshes();
    _uint newTotal = totalMeshCount + addedMeshCount;

    auto safe_resize = [&](auto& vec, _uint count)
        {
            if (vec.size() < count)
                vec.resize(count);
        };

    safe_resize(m_vecTexturesPerMesh, newTotal);
    safe_resize(m_vecUVTracksPerMesh, newTotal);
    safe_resize(m_TextureComponentName, newTotal);

    safe_resize(m_vecBloomColorPerMesh, newTotal);
    safe_resize(m_vecBloomStrengthPerMesh, newTotal);
    safe_resize(m_vecGradientBrightColorPerMesh, newTotal);
    safe_resize(m_vecGradientDarkColorPerMesh, newTotal);

    m_AdditionalModelUnits.push_back(model);
    m_AdditionalModelTags.push_back(modelTag);
    return S_OK;
}

#if defined(_DEBUG) || defined(EFFECT_TOOL)
shared_ptr<CMeshEffectTrack> CMeshEffect_Preview::Get_MeshEffectTrack() const
{
    return m_pMeshEffectTrack;
}

void CMeshEffect_Preview::Replace_MeshEffectKeyframes(const std::vector<TransformKeyframe>& keys)
{
    if (m_pMeshEffectTrack)
        m_pMeshEffectTrack->Set_Keyframes(keys);
}

void CMeshEffect_Preview::Replace_Texture(_uint meshIdx, _uint texIdx, const wstring& texTag)
{
    // Ensure outer vector size
    if (meshIdx >= m_vecTexturesPerMesh.size())
    {
        m_vecTexturesPerMesh.resize(meshIdx + 1);
        m_vecUVTracksPerMesh.resize(meshIdx + 1);
        m_TextureComponentName.resize(meshIdx + 1);
    }

    // Ensure inner vector size
    while (texIdx >= m_vecTexturesPerMesh[meshIdx].size())
        Add_EmptyTextureSlot(meshIdx);

    // 여기 추가!
    if (texIdx >= m_TextureComponentName[meshIdx].size())
        m_TextureComponentName[meshIdx].resize(texIdx + 1);

    std::wstring compName = L"Com_Texture_" + to_wstring(meshIdx) + L"_" + to_wstring(texIdx);
    m_Components.erase(compName);

    m_TextureComponentName[meshIdx][texIdx] = texTag;
    m_vecTexturesPerMesh[meshIdx][texIdx] =
        static_pointer_cast<CTexture>(
            CGameObject::Add_Component(LEVEL_STATIC, texTag.c_str(), compName.c_str())
        );
}

shared_ptr<CTextureUVEffectTrack> CMeshEffect_Preview::Get_UVTrack(_uint meshIdx, _uint texIdx) const
{
    if (meshIdx >= m_vecUVTracksPerMesh.size()) return nullptr;
    if (texIdx >= m_vecUVTracksPerMesh[meshIdx].size()) return nullptr;

    return m_vecUVTracksPerMesh[meshIdx][texIdx];
}

void CMeshEffect_Preview::Replace_UVKeyframes(_uint meshIdx, _uint texIdx, const std::vector<UVKeyframe>& keys)
{
    if (meshIdx >= m_vecUVTracksPerMesh.size()) return;
    if (texIdx >= m_vecUVTracksPerMesh[meshIdx].size()) return;

    m_vecUVTracksPerMesh[meshIdx][texIdx]->Set_Keyframes(keys);
}

void CMeshEffect_Preview::Replace_Model(const wstring& modelTag)
{
    // 기존 모델 제거
    if (m_pModelCom)
    {
        m_pModelCom.reset();
        m_Components.erase(TEXT("Com_Model"));
    }

    // 새로운 모델 등록
    auto newModel = CGameObject::Add_Component(LEVEL_STATIC, modelTag.c_str(), TEXT("Com_Model"));
    if (!newModel)
    {
        std::string msg = "Failed to replace model: " + To_String(modelTag);
        m_pGameInstance->Add_DebugMessage(msg);
        return;
    }

    m_pModelCom = static_pointer_cast<CModel>(newModel);
    m_ModelComponentName = modelTag;

    // 텍스처/트랙 배열 재설정
    _uint iNumMeshes = m_pModelCom->Get_NumMeshes();
    m_vecTexturesPerMesh.resize(iNumMeshes);
    m_TextureComponentName.resize(iNumMeshes);
    m_vecUVTracksPerMesh.resize(iNumMeshes);

    for (_uint i = 0; i < iNumMeshes; ++i)
    {
        const _uint iTexCount = 1; // 기본 텍스처 슬롯 수 (툴에서 조정 가능)

        m_vecTexturesPerMesh[i].resize(iTexCount);
        m_vecUVTracksPerMesh[i].resize(iTexCount);

        for (_uint j = 0; j < iTexCount; ++j)
        {
            wstring compName = L"Com_Texture_" + to_wstring(i) + L"_" + to_wstring(j);
            m_Components.erase(compName); // 혹시 있을 수도 있으니 안전하게 제거

            m_vecTexturesPerMesh[i][j] = static_pointer_cast<CTexture>(
                CGameObject::Add_Component(LEVEL_STATIC, TEXT("Prototype_Component_Texture_Default"), compName.c_str())
            );

            m_vecUVTracksPerMesh[i][j] = CTextureUVEffectTrack::Create(m_pDevice, m_pContext);
        }
    }

    CleanUp_InvalidTrails();
}

vector<vector<vector<UVKeyframe>>> CMeshEffect_Preview::Get_AllUVKeyframes() const
{
    vector<vector<vector<UVKeyframe>>> result;
    result.resize(m_vecUVTracksPerMesh.size()); // mesh 단위로 확보

    for (_uint mesh = 0; mesh < m_vecUVTracksPerMesh.size(); ++mesh)
    {
        const auto& meshTracks = m_vecUVTracksPerMesh[mesh];
        result[mesh].resize(meshTracks.size()); // tex 단위로 확보

        for (_uint tex = 0; tex < meshTracks.size(); ++tex)
        {
            if (meshTracks[tex])
                meshTracks[tex]->Get_Keyframes(result[mesh][tex]);
            else
                result[mesh][tex] = {}; // 빈 UVKeyframe list
        }
    }

    return result;
}

_uint CMeshEffect_Preview::Get_TextureCount(_uint meshIdx) const
{
    if (meshIdx >= m_vecTexturesPerMesh.size())
        return 0;

    return static_cast<_uint>(m_vecTexturesPerMesh[meshIdx].size());
}

wstring CMeshEffect_Preview::Get_TextureTag(_uint meshIdx, _uint texIdx) const
{
    if (meshIdx >= m_TextureComponentName.size())
        return L"";

    if (texIdx >= m_TextureComponentName[meshIdx].size())
        return L"";

    return m_TextureComponentName[meshIdx][texIdx];
}

void CMeshEffect_Preview::Add_EmptyTextureSlot(_uint meshIdx)
{
    if (meshIdx >= m_vecTexturesPerMesh.size())
    {
        m_vecTexturesPerMesh.resize(meshIdx + 1);
        m_vecUVTracksPerMesh.resize(meshIdx + 1);
        m_TextureComponentName.resize(meshIdx + 1);
    }

    m_vecTexturesPerMesh[meshIdx].push_back(nullptr);

    shared_ptr<CTextureUVEffectTrack> pTrack = CTextureUVEffectTrack::Create(m_pDevice, m_pContext);
    m_vecUVTracksPerMesh[meshIdx].push_back(pTrack);

    m_TextureComponentName[meshIdx].push_back(L"");
}

void CMeshEffect_Preview::Remove_TextureSlot(_uint meshIdx, _uint texIdx)
{
    if (meshIdx >= m_vecTexturesPerMesh.size()) return;
    if (texIdx >= m_vecTexturesPerMesh[meshIdx].size()) return;

    m_Components.erase(L"Com_Texture_" + to_wstring(meshIdx) + L"_" + to_wstring(texIdx));

    m_vecTexturesPerMesh[meshIdx].erase(m_vecTexturesPerMesh[meshIdx].begin() + texIdx);
    m_vecUVTracksPerMesh[meshIdx].erase(m_vecUVTracksPerMesh[meshIdx].begin() + texIdx);
    m_TextureComponentName[meshIdx].erase(m_TextureComponentName[meshIdx].begin() + texIdx);

    // 이름 재정렬
    for (_uint i = texIdx; i < m_vecTexturesPerMesh[meshIdx].size(); ++i)
    {
        std::wstring oldName = L"Com_Texture_" + to_wstring(meshIdx) + L"_" + to_wstring(i + 1);
        std::wstring newName = L"Com_Texture_" + to_wstring(meshIdx) + L"_" + to_wstring(i);

        auto it = m_Components.find(oldName);
        if (it != m_Components.end())
        {
            m_Components[newName] = it->second;
            m_Components.erase(it);
        }
    }
}

void CMeshEffect_Preview::Reset_All_For_Tool()
{
    // 1. 기존 데이터 제거
    m_pModelCom.reset();
    m_Components.erase(TEXT("Com_Model"));
    m_ModelComponentName.clear();

    m_AdditionalModelUnits.clear();
    m_AdditionalModelTags.clear();

    m_vecTexturesPerMesh.clear();
    m_TextureComponentName.clear();
    m_vecUVTracksPerMesh.clear();
    m_vecBloomColorPerMesh.clear();
    m_vecBloomStrengthPerMesh.clear();
    m_vecGradientBrightColorPerMesh.clear();
    m_vecGradientDarkColorPerMesh.clear();

    if (m_pMeshEffectTrack)
    {
        m_pMeshEffectTrack->Set_Keyframes({});
        m_pMeshEffectTrack->Clear_AllChildTransforms();
        m_pMeshEffectTrack->Set_Speed(1.0f);
        m_pMeshEffectTrack->Set_Loop(false);
    }

    m_eCurrentPass = MESH_EFFECT_PASS::DEFAULT;
    m_tWBParams = WB_OIT{};
    XMStoreFloat4x4(&m_CombinedWorldMatrix, XMMatrixIdentity());
    m_bActive = false;

    // 2. 기본 모델 세팅 (툴에서 항상 존재하는 안전한 프로토타입)
    std::wstring defaultModel = L"Prototype_Component_EffectModel_BardTripleStroke_nonAnim";

    if (auto component = CGameObject::Add_Component(LEVEL_STATIC, defaultModel.c_str(), TEXT("Com_Model")))
    {
        m_pModelCom = static_pointer_cast<CModel>(component);
        m_ModelComponentName = defaultModel;

        _uint meshCount = m_pModelCom->Get_NumMeshes();
        m_vecTexturesPerMesh.resize(meshCount);
        m_vecUVTracksPerMesh.resize(meshCount);
        m_TextureComponentName.resize(meshCount);
        m_vecGradientBrightColorPerMesh.resize(meshCount, _float3(1.f, 0.f, 0.f));
        m_vecGradientDarkColorPerMesh.resize(meshCount, _float3(0.f, 0.f, 0.f));
        m_vecBloomColorPerMesh.resize(meshCount, _float4(1.f, 1.f, 1.f, 1.f));
        m_vecBloomStrengthPerMesh.resize(meshCount, 0.f);

        for (_uint i = 0; i < meshCount; ++i)
        {
            m_vecTexturesPerMesh[i].resize(1);
            m_vecUVTracksPerMesh[i].resize(1);
            m_TextureComponentName[i].resize(1);

            std::wstring compName = L"Com_Texture_" + std::to_wstring(i) + L"_0";
            m_TextureComponentName[i][0] = L"Prototype_Component_Texture_Snow";
            m_Components.erase(compName);
            m_vecTexturesPerMesh[i][0] = static_pointer_cast<CTexture>(
                CGameObject::Add_Component(LEVEL_STATIC, L"Prototype_Component_Texture_Snow", compName.c_str())
            );

            m_vecUVTracksPerMesh[i][0] = CTextureUVEffectTrack::Create(m_pDevice, m_pContext);
        }
    }
    else
    {
        m_pGameInstance->Add_DebugMessage("[Reset_All_ForTool] Failed to load default model.");
    }

    CleanUp_InvalidTrails();

    m_pGameInstance->Add_DebugMessage("[Reset_All_ForTool] All values reset to default.");
}

void CMeshEffect_Preview::Set_BloomColor(_uint meshIdx, const _float4& color)
{
    if (meshIdx >= m_vecBloomColorPerMesh.size())
        m_vecBloomColorPerMesh.resize(meshIdx + 1, _float4(1.f, 1.f, 1.f, 1.f));

    m_vecBloomColorPerMesh[meshIdx] = color;
}

void CMeshEffect_Preview::Set_BloomStrength(_uint meshIdx, float strength)
{
    if (meshIdx >= m_vecBloomStrengthPerMesh.size())
        m_vecBloomStrengthPerMesh.resize(meshIdx + 1, 0.f);

    m_vecBloomStrengthPerMesh[meshIdx] = strength;
}

void CMeshEffect_Preview::Set_EmissiveStrength(_uint meshIdx, _float strength)
{
    if (meshIdx >= m_vecEmissiveStrengthPerMesh.size())
        m_vecEmissiveStrengthPerMesh.resize(meshIdx + 1, 0.f);

    m_vecEmissiveStrengthPerMesh[meshIdx] = strength;
}

_float4 CMeshEffect_Preview::Get_BloomColor(_uint meshIdx) const
{
    return (meshIdx < m_vecBloomColorPerMesh.size())
        ? m_vecBloomColorPerMesh[meshIdx]
        : _float4(1.f, 1.f, 1.f, 1.f);
}

float CMeshEffect_Preview::Get_BloomStrength(_uint meshIdx) const
{
    return (meshIdx < m_vecBloomStrengthPerMesh.size())
        ? m_vecBloomStrengthPerMesh[meshIdx]
        : 0.f;
}

_float CMeshEffect_Preview::Get_EmissiveStrength(_uint meshIdx) const
{
    return (meshIdx < m_vecEmissiveStrengthPerMesh.size())
        ? m_vecEmissiveStrengthPerMesh[meshIdx]
        : 0.f;
}

void CMeshEffect_Preview::CleanUp_InvalidTrails()
{
    _uint validMeshCount = Get_NumMeshes();

    // 1. 삭제할 유닛 인덱스 모으기
    std::vector<_uint> deleteIndices;

    for (_uint i = 0; i < m_vecTrailUnits.size(); ++i)
    {
        _uint idx = m_vecTrailUnits[i].followMeshIdx;
        if (idx >= validMeshCount || !m_pMeshEffectTrack->Has_ChildTransform(idx))
        {
            // 컴포넌트도 정리
            std::wstring compName = L"Com_Trail_" + std::to_wstring(idx);
            m_Components.erase(compName);
            deleteIndices.push_back(i);
        }
    }

    // 2. 뒤에서부터 지워야 인덱스 꼬임 없음
    for (auto it = deleteIndices.rbegin(); it != deleteIndices.rend(); ++it)
    {
        m_vecTrailUnits.erase(m_vecTrailUnits.begin() + *it);
    }

    if (!deleteIndices.empty())
    {
        m_pGameInstance->Add_DebugMessage("Cleaned up invalid trails (" + std::to_string(deleteIndices.size()) + ")");
    }
}

void CMeshEffect_Preview::Remove_TrailEffect(_uint meshIdx)
{
    auto it = std::find_if(m_vecTrailUnits.begin(), m_vecTrailUnits.end(),
        [meshIdx](const TrailUnit& unit) {
            return unit.followMeshIdx == meshIdx;
        });

    if (it != m_vecTrailUnits.end())
    {
        // 등록된 컴포넌트 이름 규칙: "Com_Trail_" + meshIdx
        std::wstring compName = L"Com_Trail_" + std::to_wstring(it->followMeshIdx);
        m_Components.erase(compName); // 그냥 컴포넌트 맵에서 제거

        m_vecTrailUnits.erase(it); // 유닛 리스트에서 제거
    }
}
#endif // _DEBUG

void CMeshEffect_Preview::Add_TrailEffect(const TrailUnit& unit)
{
    std::wstring compName = L"Com_Trail_" + std::to_wstring(unit.followMeshIdx);

    // 기존 제거
    m_Components.erase(compName);

    CParticleSystem::PARTICLE_DESC particleDesc;
    particleDesc.iNumInstance = unit.desc.trailLength;

    // Trail 컴포넌트 생성
    auto comp = CGameObject::Add_Component(LEVEL_STATIC, TEXT("Prototype_Component_TrailParticle"), compName.c_str(), &particleDesc);
    auto trail = static_pointer_cast<CTrailParticle>(comp);
    if (!trail)
    {
        m_pGameInstance->Add_DebugMessage("Failed to create TrailParticle Component");
        return;
    }

    trail->Spawn_Particle(unit.desc, CTrailParticle::TRAIL_PASS_UPDATE, unit.combinedMatrix);

    // 기존 유닛 제거
    auto it = std::find_if(m_vecTrailUnits.begin(), m_vecTrailUnits.end(),
        [&](const TrailUnit& u) { return u.followMeshIdx == unit.followMeshIdx; });

    if (it != m_vecTrailUnits.end())
        m_vecTrailUnits.erase(it);

    // 복사해서 등록
    TrailUnit copy = unit;
    copy.trail = trail;

    m_vecTrailUnits.push_back(copy);
}

_uint CMeshEffect_Preview::Get_NumMeshes() const
{
    _uint total = m_pModelCom ? m_pModelCom->Get_NumMeshes() : 0;
    for (const auto& model : m_AdditionalModelUnits)
        total += model->Get_NumMeshes();
    return total;
}

void CMeshEffect_Preview::Respawn()
{
    if (m_pMeshEffectTrack)
    {
        m_pMeshEffectTrack->Reset_Track();
        if (m_pTransformCom)
        {
            m_pMeshEffectTrack->ApplyToTransform(m_pTransformCom);
            m_pMeshEffectTrack->ApplyToChildTransforms(m_pTransformCom);
        }
    }

    for (auto& unit : m_vecTrailUnits)
    {
        if (!unit.trail) continue;

        _float4x4 world;
        XMStoreFloat4x4(&world, XMMatrixIdentity());

        if (unit.followMeshIdx >= 0 &&
            m_pMeshEffectTrack &&
            m_pMeshEffectTrack->Has_ChildTransform(unit.followMeshIdx))
        {
            world = *m_pMeshEffectTrack->Get_ChildTransform(unit.followMeshIdx)->Get_WorldMatrix_Ptr();
        }
        else if (m_pTransformCom)
        {
            world = *m_pTransformCom->Get_WorldMatrix_Ptr();
        }

        if (m_pParentWorldMatrix)
        {
            XMStoreFloat4x4(&unit.combinedMatrix,
                XMLoadFloat4x4(&world) * XMLoadFloat4x4(m_pParentWorldMatrix));
        }
        else
        {
            unit.combinedMatrix = world;
        }
    }

    for (auto& uvTrackList : m_vecUVTracksPerMesh)
    {
        for (auto& track : uvTrackList)
        {
            if (track)
                track->Reset_Track(); // UVTrack도 m_fCurrentTrackPosition = 0.f
        }
    }

    for (auto& unit : m_vecTrailUnits)
    {
        if (unit.trail)
            unit.trail->Spawn_Particle(unit.desc, CTrailParticle::TRAIL_PASS_UPDATE, unit.combinedMatrix); // 다시 스폰
    }

    m_bActive = true;
}

HRESULT CMeshEffect_Preview::LoadPresetFromJSON(const wstring& filePath, MESH_EFFECT_DESC* pDesc)
{
    if (!pDesc || filePath.empty())
        return E_FAIL;

    // JSON 파싱
    json j;
    CJson_Manager::GetInstance()->Load_Json(filePath, j);
    if (j.is_null())
    {
        m_pGameInstance->Add_DebugMessage("Failed to load JSON: " + To_String(filePath));
        return E_FAIL;
    }

    // 문자열 필드 매핑
    if (j.contains("pGameObjectName"))
    {
        pDesc->pGameObjectName = To_WString(j["pGameObjectName"].get<string>());
        pDesc->pGameObjectTag = pDesc->pGameObjectName.c_str(); // GameObject 태그 설정
    }


    if (j.contains("ParticleComponentName"))
        pDesc->ParticleComponentName = To_WString(j["ParticleComponentName"].get<string>());

    if (j.contains("ModelComponentName"))
        pDesc->ModelComponentName = To_WString(j["ModelComponentName"].get<string>());

    // 텍스처 태그 배열
    if (j.contains("TextureComponentNamePerMesh"))
    {
        pDesc->TextureComponentNamePerMesh.clear();

        for (const auto& texListJson : j["TextureComponentNamePerMesh"])
        {
            std::vector<wstring> texList;

            for (const auto& texStr : texListJson)
                texList.push_back(To_WString(texStr.get<string>()));

            pDesc->TextureComponentNamePerMesh.push_back(texList);
        }
    }

    if (j.contains("TransformKeyframes"))
    {
        pDesc->TransformKeyframes.clear();

        for (const auto& kf : j["TransformKeyframes"])
        {
            TransformKeyframe key;
            key.fTrackPosition = kf["fTrackPosition"];
            key.vPosition = {
                kf["vPosition"][0], kf["vPosition"][1], kf["vPosition"][2]
            };
            key.vScale = {
                kf["vScale"][0], kf["vScale"][1], kf["vScale"][2]
            };
            key.vRotation = {
                kf["vRotation"][0], kf["vRotation"][1], kf["vRotation"][2]
            };
            key.fAlpha = kf.value("fAlpha", 1.f);
            key.easeType = static_cast<EaseType>(kf.value("easeType", 0));
            pDesc->TransformKeyframes.push_back(key);
        }
    }

    // UVKeyframesPerMesh
    if (j.contains("UVKeyframesPerMesh"))
    {
        pDesc->UVKeyframesPerMesh.clear();

        for (const auto& meshArr : j["UVKeyframesPerMesh"])
        {
            std::vector<std::vector<UVKeyframe>> texKeyframes;

            for (const auto& texArr : meshArr)
            {
                std::vector<UVKeyframe> keyframes;
                for (const auto& kf : texArr)
                {
                    UVKeyframe key;
                    key.fTrackPosition = kf["fTrackPosition"];
                    key.vOffset = { kf["vOffset"][0], kf["vOffset"][1] };
                    key.vScale = { kf["vScale"][0], kf["vScale"][1] };
                    key.fRotationZ = kf["fRotationZ"];
                    key.easeType = static_cast<EaseType>(kf.value("easeType", 0));
                    keyframes.push_back(key);
                }
                texKeyframes.push_back(keyframes);
            }

            pDesc->UVKeyframesPerMesh.push_back(texKeyframes);
        }
    }


    if (j.contains("TrackSpeed"))
        pDesc->fTrackSpeed = j["TrackSpeed"].get<float>();

    if (j.contains("ShaderPass"))
        m_eCurrentPass = static_cast<MESH_EFFECT_PASS>(j["ShaderPass"].get<int>());

    // WB_OIT 파라미터 로드
    if (j.contains("WB_OIT"))
    {
        WB_OIT WBParams{};
        const auto& oitJson = j["WB_OIT"];
        WBParams.AlphaMode = oitJson.value("AlphaMode", 0);
        WBParams.DepthMode = oitJson.value("DepthMode", 0);
        WBParams.kAlpha = oitJson.value("kAlpha", 0.0f);
        WBParams.kDepth = oitJson.value("kDepth", 0.0f);
        WBParams.pAlpha = oitJson.value("pAlpha", 0.0f);

        Set_WBParams(WBParams);
    }

    if (j.contains("GradientBrightColors"))
    {
        m_vecGradientBrightColorPerMesh.clear();
        for (const auto& col : j["GradientBrightColors"])
        {
            _float3 bright(col[0], col[1], col[2]);
            m_vecGradientBrightColorPerMesh.push_back(bright);
        }
    }

    if (j.contains("GradientDarkColors"))
    {
        m_vecGradientDarkColorPerMesh.clear();
        for (const auto& col : j["GradientDarkColors"])
        {
            _float3 dark(col[0], col[1], col[2]);
            m_vecGradientDarkColorPerMesh.push_back(dark);
        }
    }

    if (j.contains("ChildTransformKeyframes"))
    {
        pDesc->ChildTransformKeyframes.clear();

        for (const auto& meshJson : j["ChildTransformKeyframes"])
        {
            std::vector<TransformKeyframe> meshKFs;
            for (const auto& kf : meshJson)
            {
                TransformKeyframe key;
                key.fTrackPosition = kf["fTrackPosition"];
                key.vPosition = _float3(kf["vPosition"][0], kf["vPosition"][1], kf["vPosition"][2]);
                key.vScale = _float3(kf["vScale"][0], kf["vScale"][1], kf["vScale"][2]);
                key.vRotation = _float3(kf["vRotation"][0], kf["vRotation"][1], kf["vRotation"][2]);
                key.fAlpha = kf.value("fAlpha", 1.f);
                key.easeType = static_cast<EaseType>(kf.value("easeType", 0));
                meshKFs.push_back(key);
            }
            pDesc->ChildTransformKeyframes.push_back(meshKFs);
        }
    }

    if (j.contains("AdditionalModelComponentName"))
    {
        pDesc->AdditionalModelComponentName.clear();
        for (const auto& str : j["AdditionalModelComponentName"])
        {
            pDesc->AdditionalModelComponentName.push_back(To_WString(str.get<string>()));
        }
    }

    if (j.contains("BloomColorPerMesh"))
    {
        m_vecBloomColorPerMesh.clear();
        for (const auto& col : j["BloomColorPerMesh"])
        {
            _float4 bloomColor(col[0], col[1], col[2], col[3]);
            m_vecBloomColorPerMesh.push_back(bloomColor);
        }
    }

    if (j.contains("BloomStrengthPerMesh"))
    {
        m_vecBloomStrengthPerMesh.clear();
        for (const auto& strength : j["BloomStrengthPerMesh"])
        {
            m_vecBloomStrengthPerMesh.push_back(strength.get<float>());
        }
    }

    if (j.contains("EmissiveStrengthPerMesh"))
    {
        m_vecEmissiveStrengthPerMesh.clear();
        for (const auto& strength : j["EmissiveStrengthPerMesh"])
        {
            m_vecEmissiveStrengthPerMesh.push_back(strength.get<float>());
        }
    }

    if (j.contains("IsLoop"))
        Set_Loop(j["IsLoop"].get<bool>());

    if (j.contains("TrailUnits"))
    {
        for (const auto& jt : j["TrailUnits"])
        {
            CMeshEffect_Preview::TrailUnit unit;

            unit.followMeshIdx = jt["FollowMeshIdx"];
            auto s = jt["StartColor"];  unit.desc.vStartColor = _float4(s[0], s[1], s[2], s[3]);
            auto e = jt["EndColor"];    unit.desc.vEndColor = _float4(e[0], e[1], e[2], e[3]);
            auto sz = jt["Size"];       unit.desc.vSize = _float2(sz[0], sz[1]);
            unit.desc.trailLength = jt["TrailLength"];
            unit.desc.isLoop = jt.value("IsLoop", false);

            auto bc = jt["BloomColor"];
            unit.vBloomColor = _float4(bc[0], bc[1], bc[2], bc[3]);
            unit.fBloomStrength = jt["BloomStrength"];

            Add_TrailEffect(unit);
        }
    }

    return S_OK;
}

HRESULT CMeshEffect_Preview::Ready_Components(MESH_EFFECT_DESC* pDesc)
{
    // Shader
    if (auto component = CGameObject::Add_Component(LEVEL_STATIC, TEXT("Prototype_Component_Shader_VtxMeshEffect"), TEXT("Com_Shader")))
        m_pShaderCom = static_pointer_cast<CShader>(component);

    if (auto comp = CGameObject::Add_Component(LEVEL_STATIC, TEXT("Prototype_Component_Shader_TrailParticle"), TEXT("Com_TrailShader")))
        m_pTrailShaderCom = static_pointer_cast<CShader>(comp);

    // Model
    m_ModelComponentName = pDesc->ModelComponentName;
    if (auto component = CGameObject::Add_Component(LEVEL_STATIC, pDesc->ModelComponentName, TEXT("Com_Model")))
        m_pModelCom = static_pointer_cast<CModel>(component);

    for (const auto& additionalModelTag : pDesc->AdditionalModelComponentName)
    {
        Add_AdditionalModelUnit(additionalModelTag);
    }

    if (!m_pMeshEffectTrack)
        m_pMeshEffectTrack = CMeshEffectTrack::Create(m_pDevice, m_pContext);

    if (!m_pModelCom)
        return E_FAIL;

    _uint totalMeshCount = m_pModelCom ? m_pModelCom->Get_NumMeshes() : 0;
    for (const auto& model : m_AdditionalModelUnits)
    {
        totalMeshCount += model->Get_NumMeshes();
    }

    m_vecTexturesPerMesh.resize(totalMeshCount);
    m_TextureComponentName.resize(totalMeshCount);

    m_vecGradientBrightColorPerMesh.resize(totalMeshCount, _float3(1.f, 0.f, 0.f)); // 빨강
    m_vecGradientDarkColorPerMesh.resize(totalMeshCount, _float3(0.f, 0.f, 0.f));   // 검정

    m_vecUVTracksPerMesh.resize(totalMeshCount);

    for (_uint i = 0; i < totalMeshCount; ++i)
    {
        if (i >= pDesc->TextureComponentNamePerMesh.size())
            continue;

        const auto& textureTags = pDesc->TextureComponentNamePerMesh[i];
        const _uint iTexCount = static_cast<_uint>(textureTags.size());

        m_vecTexturesPerMesh[i].resize(iTexCount);
        m_TextureComponentName[i].resize(iTexCount);
        m_vecUVTracksPerMesh[i].resize(iTexCount);

        for (_uint j = 0; j < iTexCount; ++j)
        {
            wstring compName = L"Com_Texture_" + to_wstring(i) + L"_" + to_wstring(j);

            // 그냥 방어 코드 없어져도 됨
            m_Components.erase(compName);

            m_TextureComponentName[i][j] = textureTags[j]; // 툴에서 텍스처 교체용 프로토타입 태그
            m_vecTexturesPerMesh[i][j] = static_pointer_cast<CTexture>(
                CGameObject::Add_Component(LEVEL_STATIC, textureTags[j].c_str(), compName.c_str())
            );

            m_vecUVTracksPerMesh[i][j] = CTextureUVEffectTrack::Create(m_pDevice, m_pContext);
        }
    }

    if (m_pMeshEffectTrack)
        m_pMeshEffectTrack->Set_Keyframes(pDesc->TransformKeyframes);

    // UV Track 적용
    if (pDesc->UVKeyframesPerMesh.size() >= m_vecUVTracksPerMesh.size())
    {
        for (_uint i = 0; i < m_vecUVTracksPerMesh.size(); ++i)
        {
            for (_uint j = 0; j < m_vecUVTracksPerMesh[i].size(); ++j)
            {
                if (i < pDesc->UVKeyframesPerMesh.size() &&
                    j < pDesc->UVKeyframesPerMesh[i].size())
                {
                    auto& uvTrack = m_vecUVTracksPerMesh[i][j];
                    const auto& keyframes = pDesc->UVKeyframesPerMesh[i][j];

                    uvTrack->Set_Keyframes(keyframes);
                }
            }
        }
    }


    return S_OK;
}

HRESULT CMeshEffect_Preview::Bind_ShaderResources(_int meshIndex)
{
    if (m_pMeshEffectTrack && m_pMeshEffectTrack->Has_ChildTransform(meshIndex))
    {
        auto childTransform = m_pMeshEffectTrack->Get_ChildTransform(meshIndex);

        _matrix childWorld = XMLoadFloat4x4(childTransform->Get_WorldMatrix_Ptr());

        if (m_pParentWorldMatrix)
        {
            _matrix parentWorld = XMLoadFloat4x4(m_pParentWorldMatrix);
            _matrix combinedWorld = XMMatrixMultiply(childWorld, parentWorld);

            _float4x4 finalWorld;
            XMStoreFloat4x4(&finalWorld, combinedWorld);

            if (FAILED(m_pShaderCom->Bind_Matrix("g_WorldMatrix", &finalWorld)))
            {
                m_pGameInstance->Add_DebugMessage("Failed to bind g_WorldMatrix (child * parent)");
                return E_FAIL;
            }
        }
        else
        {
            if (FAILED(m_pShaderCom->Bind_Matrix("g_WorldMatrix", childTransform->Get_WorldMatrix_Ptr())))
            {
                m_pGameInstance->Add_DebugMessage("Failed to bind g_WorldMatrix (child only)");
                return E_FAIL;
            }
        }
    }
    else if (m_pParentWorldMatrix == nullptr)
    {
        if (FAILED(m_pShaderCom->Bind_Matrix("g_WorldMatrix", m_pTransformCom->Get_WorldMatrix_Ptr())))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_WorldMatrix (self)");
            return E_FAIL;
        }
    }
    else
    {
        if (FAILED(m_pShaderCom->Bind_Matrix("g_WorldMatrix", &m_CombinedWorldMatrix)))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_WorldMatrix (combined)");
            return E_FAIL;
        }
    }

    if (FAILED(m_pShaderCom->Bind_Matrix("g_ViewMatrix", m_pGameInstance->Get_Transform_Float4x4(CPipeLine::D3DTS_VIEW))))
    {
        m_pGameInstance->Add_DebugMessage("Failed to bind g_ViewMatrix");
        return E_FAIL;
    }

    if (FAILED(m_pShaderCom->Bind_Matrix("g_ProjMatrix", m_pGameInstance->Get_Transform_Float4x4(CPipeLine::D3DTS_PROJ))))
    {
        m_pGameInstance->Add_DebugMessage("Failed to bind g_ProjMatrix");
        return E_FAIL;
    }

    if (m_eCurrentPass == MESH_EFFECT_PASS::COLOR_BLEND ||
        m_eCurrentPass == MESH_EFFECT_PASS::COLOR_BLEND_FADE_OUT ||
        m_eCurrentPass == MESH_EFFECT_PASS::COLOR_BLEND_CLAMP)
    {
        if (FAILED(m_pShaderCom->Bind_RawValue("g_GradientColorBright", &m_vecGradientBrightColorPerMesh[meshIndex], sizeof(_float3))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_GradientColorBright");
            return E_FAIL;
        }

        if (FAILED(m_pShaderCom->Bind_RawValue("g_GradientColorDark", &m_vecGradientDarkColorPerMesh[meshIndex], sizeof(_float3))))
        {
            m_pGameInstance->Add_DebugMessage("Failed to bind g_GradientColorDark");
            return E_FAIL;
        }
    }

    if (FAILED(m_pShaderCom->Bind_RawValue("g_WB", &m_tWBParams, sizeof(WB_OIT))))
        return E_FAIL;

    _float fTime = 0.f;
    m_pMeshEffectTrack->Get_CurrentTrackPosition(fTime);
    if (FAILED(m_pShaderCom->Bind_RawValue("g_Time", &fTime, sizeof(_float))))
        return E_FAIL;

    return S_OK;
}

shared_ptr<CMeshEffect_Preview> CMeshEffect_Preview::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pGameInstance = shared_ptr<CMeshEffect_Preview>(new CMeshEffect_Preview(pDevice, pContext));

    if (FAILED(pGameInstance->Initialize_Prototype()))
    {
        MSG_BOX("Failed to Create : CMeshEffect_Preview");
    }

    return pGameInstance;
}

shared_ptr<CGameObject> CMeshEffect_Preview::Clone(void* pArg)
{
    auto pGameInstance = shared_ptr<CMeshEffect_Preview>(new CMeshEffect_Preview(*this));

    if (FAILED(pGameInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Clone : CMeshEffect_Preview");
    }

    return pGameInstance;
}
