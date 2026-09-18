#pragma once
#include "EffectPresetSerializer.h"
#include "EffectImageLibrary.h"

BEGIN(Client)
#if defined(_DEBUG) || defined(EFFECT_TOOL)
class CEffectMeshEditor final
{
public:
    void Initialize(const shared_ptr<CMeshEffect_Preview>& pPreview, const vector<wstring>& modelTags, CEffectImageLibrary& images);
    void Render();
    void Apply_Texture(const wstring& tag);
private:
    using NamedMeshPreset = CEffectPresetSerializer::NamedMeshPreset;
    using PresetStorage = CEffectPresetSerializer::PresetStorage;
    void ShowMeshEffectPanel();
    void ShowMeshEffectEditor();
    void ShowMeshModelSelector();
    bool ShowTextureSlotEditor(_uint meshIdx, _uint texIdx);
    void ShowUVTrackInline(_uint meshIdx, _uint texIdx);
    void ShowMeshTransformTrackEditor();
    void ShowChildMeshTransformTrackEditor();
    void ShowMeshPresetManager();
    void UpdateDisplayTags();

private:
    shared_ptr<CMeshEffect_Preview> m_pMeshEffectPreview;
    vector<wstring> m_vecEffectMeshTags;
    CEffectImageLibrary* m_pImages = nullptr;
    PresetStorage m_Presets;
    _uint m_iSelectedMesh = 0;
    _uint m_iSelectedTexture = 0;
    std::vector<TransformKeyframe> m_EditTransformKeys = {};
    std::vector<vector<TransformKeyframe>> m_EditMeshTransformKeys = {}; // 각 메쉬별로 Transform 키프레임 저장
    std::map<std::pair<_uint, _uint>, std::vector<UVKeyframe>> uvTrackCache = {};
    std::set<std::pair<_uint, _uint>> initialized = {};
    bool m_bEditingMeshTransformKeys = false;
    bool m_bEditingUVTrack = false;
    int m_SelectedUVTexIdx = 0;
    int m_SelectedUVMeshIdx = 0;
    float m_fMeshTrackSpeed = 1.0f; // MeshEffectTrack 속도 조절
    std::vector<std::string> m_vecDisplayTags = {};
    int m_iLastMainIdx = -1;
    int m_iSelectedMeshPresetIndex = -1;
    const char* easingNames[29] = {
    "Linear",
    "EaseInSine",
    "EaseOutSine",
    "EaseInOutSine",
    "EaseInQuad",
    "EaseOutQuad",
    "EaseInOutQuad",
    "EaseInCubic",
    "EaseOutCubic",
    "EaseInOutCubic",
    "EaseInQuart",
    "EaseOutQuart",
    "EaseInOutQuart",
    "EaseInQuint",
    "EaseOutQuint",
    "EaseInOutQuint",
    "EaseInExpo",
    "EaseOutExpo",
    "EaseInOutExpo",
    "EaseInBack",
    "EaseOutBack",
    "EaseInOutBack",
    "EaseInElastic",
    "EaseOutElastic",
    "EaseInOutElastic",
    "EaseInBounce",
    "EaseOutBounce",
    "EaseInOutBounce",
    "EaseStep"
    };
};
#endif
END
