#pragma once
#include "PointParticle_Preview.h"
#include "QuadParticle_Preview.h"
#include "TrailParticle_Preview.h"
#include "MeshEffect_Preview.h"

BEGIN(Client)
#if defined(_DEBUG) || defined(EFFECT_TOOL)
class CEffectPresetSerializer final
{
public:
    struct NamedPointPreset
    {
        std::wstring GameObjectname = {};
        std::wstring TextureComponentName = {};
        std::wstring ShaderComponentName = {};
        std::wstring ParticleComponentName = {};
        CPointParticle::POINT_PARTICLE_DESC desc = {};
        SpriteUV spriteUV = {}; // SpriteUV 정보 추가
        _bool isLoop = false; // true면 Spawn_Particle 호출 시 계속해서 파티클을 생성함
        CPointParticle_Preview::POINT_PARTICLE_SHADER_PASS ePass = CPointParticle_Preview::POINT_PARTICLE_SHADER_PASS::POINT_PASS_UPDATE;
        _float4 bloomColor = { 1.f, 1.f, 1.f, 1.f };
        float bloomStrength = 0.f;
        float emissiveStrength = 0.f;
        Engine::RENDERGROUP eRenderGroup = Engine::RENDERGROUP::RENDER_EFFECT; // 렌더링 그룹
        bool bUseOrthoProjection = false;
        bool bUseLifeTime = false; // 생명 시간 사용 여부
        float fLifeTime = 0.f; // 전체 생명 시간
    };

    struct NamedQuadPreset
    {
        std::wstring GameObjectname = {};
        std::wstring TextureComponentName = {};
        std::wstring ShaderComponentName = {};
        std::wstring ParticleComponentName = {};
        CQuadParticle::QUAD_PARTICLE_DESC desc = {};
        SpriteUV spriteUV = {}; // SpriteUV 정보 추가
        _bool isLoop = false; // true면 Spawn_Particle 호출 시 계속해서 파티클을 생성함
        CQuadParticle_Preview::QUAD_PARTICLE_SHADER_PASS ePass = CQuadParticle_Preview::QUAD_PARTICLE_SHADER_PASS::QUAD_PASS_UPDATE;
        _float4 bloomColor = { 1.f, 1.f, 1.f, 1.f };
        float bloomStrength = 0.f;
        float emissiveStrength = 0.f;
        Engine::RENDERGROUP eRenderGroup = Engine::RENDERGROUP::RENDER_EFFECT; // 렌더링 그룹
        CQuadParticle::QUAD_PARTICLE_VERTEX_TYPE eType = CQuadParticle::QUAD_PARTICLE_VERTEX_TYPE::SINGLE;
        bool bUseLifeTime = false; // 생명 시간 사용 여부
        float fLifeTime = 0.f; // 전체 생명 시간
    };

    struct NamedTrailPreset
    {
        std::wstring GameObjectname = {};
        CTrailParticle::TRAIL_PARTICLE_DESC desc = {};
        CTrailParticle::TRAIL_COMPUTE_PASS ePass = CTrailParticle::TRAIL_COMPUTE_PASS::TRAIL_PASS_UPDATE;
        _float4 bloomColor = { 1.f, 1.f, 1.f, 1.f };
        float bloomStrength = 0.f;
        float emissiveStrength = 0.f;
        Engine::RENDERGROUP eRenderGroup = Engine::RENDERGROUP::RENDER_EFFECT; // 렌더링 그룹
    };

    struct NamedMeshPreset
    {
        std::wstring GameObjectName = {};
        std::wstring ModelComponentName = {};
        std::vector<std::wstring> AdditionalModelComponentName = {};
        std::vector<std::vector<std::wstring>> TextureComponentNamePerMesh = {}; // [mesh][tex]
        std::vector<TransformKeyframe> TransformKeyframes = {};
        std::vector<vector<TransformKeyframe>> ChildTransformKeyframes = {}; // 각 메쉬에 대한 Transform 키프레임들
        std::vector<std::vector<std::vector<UVKeyframe>>> UVKeyframesPerMesh = {};

        float fTrackSpeed = 1.0f; // MeshEffectTrack 속도 조절

        CMeshEffect_Preview::MESH_EFFECT_PASS ePass = CMeshEffect_Preview::MESH_EFFECT_PASS::DEFAULT;

        std::vector<_float3> GradientBrightColors = {};
        std::vector<_float3> GradientDarkColors = {};

        std::vector<_float4> BloomColorPerMesh = {};
        std::vector<float> BloomStrengthPerMesh = {};
        std::vector<float> EmissiveStrengthPerMesh = {}; // 각 메쉬의 Emissive 강도

        std::vector<CMeshEffect_Preview::TrailUnit> TrailUnits;
    };

    struct PresetStorage
    {
        std::vector<NamedPointPreset> PointPresets = {};
        std::vector<NamedQuadPreset>  QuadPresets = {};
        std::vector<NamedTrailPreset> TrailPresets = {};
        std::vector<NamedMeshPreset>  MeshPresets = {};
    };

    static void SaveJsonPreset(const std::string& fileName, NamedPointPreset preset, const shared_ptr<CPointParticle_Preview>& pPreview);
    static void SaveJsonPreset_Quad(const std::string& fileName, NamedQuadPreset preset, const shared_ptr<CQuadParticle_Preview>& pPreview);
    static void LoadJsonPreset(const std::string& fileNameOnly, PresetStorage& outPresets, const shared_ptr<CPointParticle_Preview>& pPreview);
    static void LoadJsonPreset_Quad(const std::string& fileNameOnly, PresetStorage& outPresets, const shared_ptr<CQuadParticle_Preview>& pPreview);
    static void SaveJsonPreset_MeshEffect(const std::string& fileNameOnly, PresetStorage& outPresets, const shared_ptr<CMeshEffect_Preview>& pPreview);
    static void LoadJsonPreset_MeshEffect(const std::string& fileNameOnly, PresetStorage& outPresets, const shared_ptr<CMeshEffect_Preview>& pPreview);
};
#endif
END
