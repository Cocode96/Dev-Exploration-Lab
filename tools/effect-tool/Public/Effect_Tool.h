#pragma once
#include "Client_Defines.h"
#include "Tool.h"
#include "EffectPresetSerializer.h"
#include "EffectImageLibrary.h"
#include "EffectMeshEditor.h"
#include "PointParticle_Preview.h"
#include "Camera_EffectTool.h"
#include "QuadParticle_Preview.h"
#include "TrailParticle_Preview.h"
#include "MeshEffect_Preview.h"
#include "EffectPresetObject.h"


BEGIN(Client)

class CEffect_Tool final : public CTool
{
#if defined(_DEBUG) || defined(EFFECT_TOOL)
    using NamedPointPreset = CEffectPresetSerializer::NamedPointPreset;
    using NamedQuadPreset = CEffectPresetSerializer::NamedQuadPreset;
    using NamedTrailPreset = CEffectPresetSerializer::NamedTrailPreset;
    using NamedMeshPreset = CEffectPresetSerializer::NamedMeshPreset;
    using PresetStorage = CEffectPresetSerializer::PresetStorage;

    struct WorkingSubEffect
    {
        std::string  type = {};       // "PointParticle" , ...
        std::wstring filePath = {};   // 개별 이펙트 json
        float        delay = 0.f;
        int           idx = 0;        // 이펙트 인덱스 (0부터 시작)
    };

    struct PackageInfo
    {
        std::wstring               mainName = {};   // "MorrighanBeam"
        std::wstring               jsonPath = {};
        std::vector<WorkingSubEffect> effects = {}; // Sub-Effects
    };

public:
    CEffect_Tool() = default;
    virtual ~CEffect_Tool() = default;

public:
    void		Initialize() override;
    void		Update() override;
    void		Render() override;
    void		Release() override;
    void Render_Toolbar();
    void Set_PreviewInput(bool enabled) { if (m_pCamera) m_pCamera->Set_InputEnabled(enabled); }
    void Replay_Selected();
    void Apply_Image(const wstring& tag);
    int Get_EffectType() const { return m_iEffectType; }
    void Set_EffectType(int type) { m_iEffectType = std::clamp(type, 0, 4); }
    CEffectImageLibrary& Get_Images() { return m_ImageLibrary; }
    void On_DropFiles(const vector<wstring>& files) override { m_ImageLibrary.Import_Files(files); }

private:
    bool Begin_PropertyGroup(const char* label, int section, bool open = true);
#pragma region Panel
    void ShowPointParticlePanel();
    void ShowQuadParticlePanel();
    void ShowTrailParticlePanel();
    void ShowPresetPackagePanel();
    void ShowTriggerPresetPanel();
    void ShowModelAnimationContrller();
#pragma endregion


#pragma region PresetManager
    void ShowPointPresetManager();
    void HandlePointPresetSavePopup();
    void ShowPointPresetJsonList();
    void ShowPointPresetMemoryList();

    void ShowQuadPresetManager();
    void ShowTrailPresetManager();
#pragma endregion

#pragma region Particle Camera
    void PointParticleFocusOnOff();
#pragma endregion

#pragma region ParticleTexture Editor
    void SelectPointParticleTexture(SpriteUV& spriteUV, bool& bChanged);
    void SelectQuadParticleTexture(SpriteUV& spriteUV, bool& bChanged);

    void ShowPointSpriteUVEditor();
    void ShowQuadSpriteUVEditor();
#pragma endregion

#pragma region LoadSavePreset
    void SaveJsonPreset(const std::string& fileName, NamedPointPreset preset);
    void LoadJsonPreset(const std::string& fileNameOnly, PresetStorage& outPresets);
    void SaveJsonPreset_Quad(const std::string& fileName,  NamedQuadPreset preset);
    void LoadJsonPreset_Quad(const std::string& fileNameOnly, PresetStorage& outPresets);
    void SaveJsonPreset_MeshEffect(const std::string& fileNameOnly, PresetStorage& outPresets);
    void LoadJsonPreset_MeshEffect(const std::string& fileNameOnly, PresetStorage& outPresets);
#pragma endregion

#pragma region PackageManagement
    void AutoBuildPackage(const std::wstring& mainName, const std::wstring& folder = L"../Bin/DataFiles/EffectPresets/");
    void DiscoverAllPackages(const std::wstring& folder);
    bool WritePackageJson(const std::wstring& fullPath, const std::vector<WorkingSubEffect>& vec);
    _bool ApplyPresetDelay(std::vector<WorkingSubEffect> pWorkPreset);
    void ReplayPresetPreview();
#pragma endregion


private: // Initialize
    void Ready_GameObject();
    HRESULT Ready_All_EffectMesh();
    void Ready_MeshEffectPrototypeNames();
    void Ready_PlayerModel();

public:
    const char* GetName() const override;

private:
    int m_iEffectType = 0;
    int m_iTrailPass = 0;
    CEffectImageLibrary m_ImageLibrary;
    CEffectMeshEditor m_MeshEditor;

    CPointParticle::POINT_PARTICLE_DESC m_PointDesc{};
    CQuadParticle::QUAD_PARTICLE_DESC m_QuadDesc{};
    CTrailParticle::TRAIL_PARTICLE_DESC m_TrailDesc{};
    CMeshEffect_Preview::MESH_EFFECT_DESC m_MeshDesc{};

    vector<NamedPointPreset> m_PointPresets = {};
    vector<NamedQuadPreset>  m_QuadPressets = {};
    vector<NamedTrailPreset>  m_TrialPressets = {};
    vector<NamedMeshPreset> m_MeshPresets = {};

    PresetStorage m_Presets;
    shared_ptr<CPointParticle_Preview> m_pPointParticlePreview = nullptr;
    shared_ptr<CQuadParticle_Preview> m_pQuadParticlePreview = nullptr;
    shared_ptr<CTrailParticle_Preview> m_pTrailParticlePreview = nullptr;
    shared_ptr<CMeshEffect_Preview> m_pMeshEffectPreview = nullptr;
    shared_ptr<CEffectPresetObject> m_pPresetPreview = nullptr;


    shared_ptr<CCamera_EffectTool> m_pCamera = nullptr;

    _bool m_bLoop = false; // true면 Spawn_Particle 호출 시 계속해서 파티클을 생성함
    _bool m_bloopPreview = false;







    std::vector<PackageInfo> m_allPackages = {};    // ← 폴더 전체를 스캔해 채움
    int m_selectedPackage = -1;                // UI 선택 인덱스
    std::vector<WorkingSubEffect> m_workingPreset = {}; // = 현재 편집 대상

private:
    // Particle Texture 목록

    // MeshEffect 전용 텍스처 목록
    std::vector<std::wstring> m_vecEffectMeshTags = {};


    // MeshEffect 프리뷰용 텍스처

    int m_iSelectedTextureIndex = 0;
    int m_iSelectedQuadTextureIndex = 0;


#else
public:
    CEffect_Tool() = default;
    CEffect_Tool(const CEffect_Tool&) = default;
    CEffect_Tool& operator=(const CEffect_Tool&) = default;
public:
    void		Initialize() override {};
    void		Update() override {};
    void		Render() override {};
    void		Release() override {};
#endif
};

END
