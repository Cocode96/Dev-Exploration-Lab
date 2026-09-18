#include "EffectPresetSerializer.h"
#include "GameInstance.h"
#include "Json_Manager.h"

#if defined(_DEBUG) || defined(EFFECT_TOOL)

void CEffectPresetSerializer::SaveJsonPreset(const std::string& fileName, NamedPointPreset preset, const shared_ptr<CPointParticle_Preview>& pPreview)
{
    if (!pPreview)
        return;
    std::string fullPath = "../Bin/DataFiles/EffectPresets/" + fileName;
    std::filesystem::create_directories("../Bin/DataFiles/EffectPresets/");

    nlohmann::json j;
    j["GameObjectName"] = To_String(preset.GameObjectname);
    j["TextureComponentName"] = To_String(preset.TextureComponentName);
    j["ShaderComponentName"] = To_String(preset.ShaderComponentName);
    j["ParticleComponentName"] = To_String(preset.ParticleComponentName);
    j["IsLoop"] = preset.isLoop;
    j["ShaderPass"] = pPreview ? pPreview->Get_ShaderPass() : CPointParticle_Preview::POINT_PARTICLE_SHADER_PASS::POINT_PASS_UPDATE;

    auto WBParams =  pPreview->Get_WBParams();
    j["WB_OIT"] =
    {
        { "AlphaMode", WBParams.AlphaMode },
        { "DepthMode", WBParams.DepthMode },
        { "kAlpha", WBParams.kAlpha },
        { "kDepth", WBParams.kDepth },
        { "pAlpha", WBParams.pAlpha }
    };

    const auto& d = preset.desc;
    j["PointDesc"] = {
        { "OriginMin", { d.OriginMin.x, d.OriginMin.y, d.OriginMin.z } },
        { "OriginMax", { d.OriginMax.x, d.OriginMax.y, d.OriginMax.z } },
        { "VelocityMin", { d.velocityMin.x, d.velocityMin.y, d.velocityMin.z } },
        { "VelocityMax", { d.velocityMax.x, d.velocityMax.y, d.velocityMax.z } },
        { "AccelerationMin", { d.accelerationMin.x, d.accelerationMin.y, d.accelerationMin.z } },
        { "AccelerationMax", { d.accelerationMax.x, d.accelerationMax.y, d.accelerationMax.z } },
        { "StartColor", { d.startColor.x, d.startColor.y, d.startColor.z, d.startColor.w } },
        { "EndColor", { d.endColor.x, d.endColor.y, d.endColor.z, d.endColor.w } },
        { "StartSize", { d.startSize.x, d.startSize.y } },
        { "EndSize", { d.endSize.x, d.endSize.y } },
        { "LifetimeMin", d.lifetimeMin },
        { "LifetimeMax", d.lifetimeMax },
        { "SpeedMin", d.speedMin },
        { "SpeedMax", d.speedMax }
    };

    preset.spriteUV = pPreview ? pPreview->Get_SpriteUV() : SpriteUV{};

    j["SpriteUV"] = {
        { "UseSpriteSheet", preset.spriteUV.m_bUseSpriteSheet },
        { "FrameX", preset.spriteUV.m_iSpriteFrameX },
        { "FrameY", preset.spriteUV.m_iSpriteFrameY },
        { "MaxX", preset.spriteUV.m_iSpriteMaxX },
        { "MaxY", preset.spriteUV.m_iSpriteMaxY },
        { "Interval", preset.spriteUV.m_fSpriteInterval },
        { "Offset", { preset.spriteUV.m_vSpriteUVOffset.x, preset.spriteUV.m_vSpriteUVOffset.y } },
        { "Scale", { preset.spriteUV.m_vSpriteUVScale.x, preset.spriteUV.m_vSpriteUVScale.y } },
        { "ActiveSRVIndex", preset.spriteUV.m_iActiveSRVIndex },
        { "NumSRVs", preset.spriteUV.m_iNumSRVs },
        { "MaxValidFrameCount", preset.spriteUV.m_iMaxValidFrameCount }
    };

    j["InstanceCount"] = pPreview ? pPreview->Get_InstanceCount() : 0;

    j["BloomColor"] = { preset.bloomColor.x, preset.bloomColor.y, preset.bloomColor.z, preset.bloomColor.w };
    j["BloomStrength"] = preset.bloomStrength;
    j["EmissiveStrength"] = preset.emissiveStrength;

    j["UseOrthoProjection"] = preset.bUseOrthoProjection;
    j["RenderGroup"] = preset.eRenderGroup;

    j["UseLifeTime"] = preset.bUseLifeTime;
    j["LifeTime"] = preset.fLifeTime;

    try
    {
        std::ofstream out(fullPath);
        out << std::setw(4) << j;
        out.close();

        CGameInstance::GetInstance()->Add_DebugMessage("Saved Preset JSON: " + fileName);
    }
    catch (const std::exception& e)
    {
        CGameInstance::GetInstance()->Add_DebugMessage("JSON save error: " + std::string(e.what()));
    }
}

void CEffectPresetSerializer::SaveJsonPreset_Quad(const std::string& fileName, NamedQuadPreset preset, const shared_ptr<CQuadParticle_Preview>& pPreview)
{
    if (!pPreview)
        return;
    std::string fullPath = "../Bin/DataFiles/EffectPresets/" + fileName;

    std::filesystem::create_directories("../Bin/DataFiles/EffectPresets/");

    nlohmann::json j;
    j["GameObjectName"] = To_String(preset.GameObjectname);
    j["TextureComponentName"] = To_String(preset.TextureComponentName);
    j["ShaderComponentName"] = To_String(preset.ShaderComponentName);
    j["ParticleComponentName"] = To_String(preset.ParticleComponentName);
    j["IsLoop"] = preset.isLoop;
    j["ShaderPass"] = pPreview ? pPreview->Get_ShaderPass() : CQuadParticle_Preview::QUAD_PARTICLE_SHADER_PASS::QUAD_PASS_UPDATE;

    auto WBParams = pPreview->Get_WBParams();
    j["WB_OIT"] =
    {
        { "AlphaMode", WBParams.AlphaMode },
        { "DepthMode", WBParams.DepthMode },
        { "kAlpha", WBParams.kAlpha },
        { "kDepth", WBParams.kDepth },
        { "pAlpha", WBParams.pAlpha }
    };

    const auto& d = preset.desc;
    j["QuadDesc"] = {
        { "OriginMin", {d.OriginMin.x, d.OriginMin.y, d.OriginMin.z} },
        { "OriginMax", {d.OriginMax.x, d.OriginMax.y, d.OriginMax.z} },
        { "VelocityMin", {d.VelocityMin.x, d.VelocityMin.y, d.VelocityMin.z} },
        { "VelocityMax", {d.VelocityMax.x, d.VelocityMax.y, d.VelocityMax.z} },
        { "AccelMin", {d.AccelMin.x, d.AccelMin.y, d.AccelMin.z} },
        { "AccelMax", {d.AccelMax.x, d.AccelMax.y, d.AccelMax.z} },
        { "RotationMin", {d.RotationMin.x, d.RotationMin.y, d.RotationMin.z} },
        { "RotationMax", {d.RotationMax.x, d.RotationMax.y, d.RotationMax.z} },
        { "AngularVelMin", {d.AngularVelMin.x, d.AngularVelMin.y, d.AngularVelMin.z} },
        { "AngularVelMax", {d.AngularVelMax.x, d.AngularVelMax.y, d.AngularVelMax.z} },
        { "ColorMin", {d.ColorMin.x, d.ColorMin.y, d.ColorMin.z, d.ColorMin.w} },
        { "ColorMax", {d.ColorMax.x, d.ColorMax.y, d.ColorMax.z, d.ColorMax.w} },
        { "SizeMin", {d.SizeMin.x, d.SizeMin.y} },
        { "SizeMax", {d.SizeMax.x, d.SizeMax.y} },
        { "SpeedMin", d.SpeedMin },
        { "SpeedMax", d.SpeedMax },
        { "LifetimeMin", d.LifetimeMin },
        { "LifetimeMax", d.LifetimeMax }
    };

    preset.spriteUV = pPreview ? pPreview->Get_SpriteUV() : SpriteUV{};

    j["SpriteUV"] = {
        { "UseSpriteSheet", preset.spriteUV.m_bUseSpriteSheet },
        { "FrameX", preset.spriteUV.m_iSpriteFrameX },
        { "FrameY", preset.spriteUV.m_iSpriteFrameY },
        { "MaxX", preset.spriteUV.m_iSpriteMaxX },
        { "MaxY", preset.spriteUV.m_iSpriteMaxY },
        { "Interval", preset.spriteUV.m_fSpriteInterval },
        { "Offset", { preset.spriteUV.m_vSpriteUVOffset.x, preset.spriteUV.m_vSpriteUVOffset.y } },
        { "Scale", { preset.spriteUV.m_vSpriteUVScale.x, preset.spriteUV.m_vSpriteUVScale.y } },
        { "ActiveSRVIndex", preset.spriteUV.m_iActiveSRVIndex },
        { "NumSRVs", preset.spriteUV.m_iNumSRVs },
        { "MaxValidFrameCount", preset.spriteUV.m_iMaxValidFrameCount }
    };

    j["InstanceCount"] = pPreview ? pPreview->Get_InstanceCount() : 0;

    j["BloomColor"] = { preset.bloomColor.x, preset.bloomColor.y, preset.bloomColor.z, preset.bloomColor.w };
    j["BloomStrength"] = preset.bloomStrength;
    j["EmissiveStrength"] = preset.emissiveStrength;

    j["VertexType"] = pPreview->Get_VertexType();

    j["UseLifeTime"] = preset.bUseLifeTime;
    j["LifeTime"] = preset.fLifeTime;

    try
    {
        std::ofstream out(fullPath);
        out << std::setw(4) << j;
        out.close();

        CGameInstance::GetInstance()->Add_DebugMessage("Saved Preset JSON: " + fileName);
    }
    catch (const std::exception& e)
    {
        CGameInstance::GetInstance()->Add_DebugMessage("JSON save error: " + std::string(e.what()));
    }
}

void CEffectPresetSerializer::LoadJsonPreset(const std::string& fileNameOnly, PresetStorage& outPresets, const shared_ptr<CPointParticle_Preview>& pPreview)
{
    if (!pPreview)
        return;
    std::string fullPath = "../Bin/DataFiles/EffectPresets/" + fileNameOnly + ".json";

    try
    {
        std::ifstream inFile(fullPath);
        if (!inFile.is_open())
        {
            CGameInstance::GetInstance()->Add_DebugMessage("Failed to open file: " + fullPath);
            return;
        }

        nlohmann::json rootJson;
        inFile >> rootJson;
        inFile.close();

        NamedPointPreset loadedPreset{};
        CJson_Manager::Load_WString(loadedPreset.GameObjectname, "GameObjectName", rootJson);
        CJson_Manager::Load_WString(loadedPreset.TextureComponentName, "TextureComponentName", rootJson);
        CJson_Manager::Load_WString(loadedPreset.ShaderComponentName, "ShaderComponentName", rootJson);
        CJson_Manager::Load_WString(loadedPreset.ParticleComponentName, "ParticleComponentName", rootJson);

        rootJson.contains("ShaderPass") ?
            loadedPreset.ePass = static_cast<CPointParticle_Preview::POINT_PARTICLE_SHADER_PASS>(rootJson["ShaderPass"].get<int>()) : CPointParticle_Preview::POINT_PARTICLE_SHADER_PASS::POINT_PASS_UPDATE;

        // isLoop (안전하게 처리)
        if (rootJson.contains("IsLoop"))
            loadedPreset.isLoop = rootJson["IsLoop"].get<bool>();


        // WB_OIT 파라미터 로드
        if (rootJson.contains("WB_OIT"))
        {
            WB_OIT WBParams{};
            const auto& oitJson = rootJson["WB_OIT"];
            WBParams.AlphaMode = oitJson.value("AlphaMode", 0);
            WBParams.DepthMode = oitJson.value("DepthMode", 0);
            WBParams.kAlpha = oitJson.value("kAlpha", 0.0f);
            WBParams.kDepth = oitJson.value("kDepth", 0.0f);
            WBParams.pAlpha = oitJson.value("pAlpha", 0.0f);

            pPreview->Set_WBParams(WBParams);
        }

        // desc 구조
        const auto& descJson = rootJson["PointDesc"];
        auto& desc = loadedPreset.desc;

        auto LoadVec3 = [](const nlohmann::json& j) -> _float3 {
            return _float3{ j[0].get<float>(), j[1].get<float>(), j[2].get<float>() };
            };
        auto LoadVec4 = [](const nlohmann::json& j) -> _float4 {
            return _float4{ j[0].get<float>(), j[1].get<float>(), j[2].get<float>(), j[3].get<float>() };
            };
        auto LoadVec2 = [](const nlohmann::json& j) -> _float2 {
            return _float2{ j[0].get<float>(), j[1].get<float>() };
            };

        desc.OriginMin = LoadVec3(descJson["OriginMin"]);
        desc.OriginMax = LoadVec3(descJson["OriginMax"]);
        desc.velocityMin = LoadVec3(descJson["VelocityMin"]);
        desc.velocityMax = LoadVec3(descJson["VelocityMax"]);
        desc.accelerationMin = LoadVec3(descJson["AccelerationMin"]);
        desc.accelerationMax = LoadVec3(descJson["AccelerationMax"]);
        desc.startColor = LoadVec4(descJson["StartColor"]);
        desc.endColor = LoadVec4(descJson["EndColor"]);
        desc.startSize = LoadVec2(descJson["StartSize"]);
        desc.endSize = LoadVec2(descJson["EndSize"]);
        desc.lifetimeMin = descJson["LifetimeMin"].get<float>();
        desc.lifetimeMax = descJson["LifetimeMax"].get<float>();
        desc.speedMin = descJson["SpeedMin"].get<float>();
        desc.speedMax = descJson["SpeedMax"].get<float>();

        if (rootJson.contains("SpriteUV"))
        {
            const auto& s = rootJson["SpriteUV"];
            auto& uv = loadedPreset.spriteUV;

            uv.m_bUseSpriteSheet = s.value("UseSpriteSheet", false);
            uv.m_iSpriteFrameX = s.value("FrameX", 0);
            uv.m_iSpriteFrameY = s.value("FrameY", 0);
            uv.m_iSpriteMaxX = s.value("MaxX", 1);
            uv.m_iSpriteMaxY = s.value("MaxY", 1);
            uv.m_fSpriteInterval = s.value("Interval", 0.0f);
            uv.m_vSpriteUVOffset = _float2(s["Offset"][0], s["Offset"][1]);
            uv.m_vSpriteUVScale = _float2(s["Scale"][0], s["Scale"][1]);
            uv.m_iActiveSRVIndex = s.value("ActiveSRVIndex", 0);
            uv.m_iNumSRVs = s.value("NumSRVs", 1);
            uv.m_iMaxValidFrameCount = s.value("MaxValidFrameCount", -1);

            loadedPreset.spriteUV = uv;
        }

        // BloomColor
        if (rootJson.contains("BloomColor"))
        {
            const auto& c = rootJson["BloomColor"];
            loadedPreset.bloomColor = _float4(c[0], c[1], c[2], c[3]);
        }

        // BloomStrength
        if (rootJson.contains("BloomStrength"))
        {
            loadedPreset.bloomStrength = rootJson["BloomStrength"].get<float>();
        }

        if (rootJson.contains("EmissiveStrength"))
        {
            loadedPreset.emissiveStrength = rootJson["EmissiveStrength"].get<float>();
        }

        if (rootJson.contains("UseLifeTime"))
        {
            loadedPreset.bUseLifeTime = rootJson["UseLifeTime"].get<bool>();
        }

        if (rootJson.contains("LifeTime"))
        {
            loadedPreset.fLifeTime = rootJson["LifeTime"].get<float>();
        }

        pPreview->Set_SpriteUV(loadedPreset.spriteUV);

        outPresets.PointPresets.push_back(loadedPreset);

        if (rootJson.contains("InstanceCount") && pPreview)
        {
            pPreview->Resize_InstanceCount(rootJson["InstanceCount"].get<int>());
        }

        CGameInstance::GetInstance()->Add_DebugMessage("Loaded Preset: " + To_String(loadedPreset.GameObjectname));
    }
    catch (const std::exception& e)
    {
        CGameInstance::GetInstance()->Add_DebugMessage("JSON load error: " + std::string(e.what()));
    }
    catch (...)
    {
        CGameInstance::GetInstance()->Add_DebugMessage("Unknown error during JSON load: " + fullPath);
    }
}

void CEffectPresetSerializer::LoadJsonPreset_Quad(const std::string& fileNameOnly, PresetStorage& outPresets, const shared_ptr<CQuadParticle_Preview>& pPreview)
{
    if (!pPreview)
        return;
    std::string fullPath = "../Bin/DataFiles/EffectPresets/" + fileNameOnly + ".json";

    try
    {
        std::ifstream inFile(fullPath);
        if (!inFile.is_open())
        {
            CGameInstance::GetInstance()->Add_DebugMessage("Failed to open file: " + fullPath);
            return;
        }

        nlohmann::json rootJson;
        inFile >> rootJson;
        inFile.close();

        NamedQuadPreset loadedPreset{};
        CJson_Manager::Load_WString(loadedPreset.GameObjectname, "GameObjectName", rootJson);
        CJson_Manager::Load_WString(loadedPreset.TextureComponentName, "TextureComponentName", rootJson);
        CJson_Manager::Load_WString(loadedPreset.ShaderComponentName, "ShaderComponentName", rootJson);
        CJson_Manager::Load_WString(loadedPreset.ParticleComponentName, "ParticleComponentName", rootJson);

        rootJson.contains("ShaderPass") ?
            loadedPreset.ePass = static_cast<CQuadParticle_Preview::QUAD_PARTICLE_SHADER_PASS>(rootJson["ShaderPass"].get<int>()) : CQuadParticle_Preview::QUAD_PARTICLE_SHADER_PASS::QUAD_PASS_UPDATE;

        // WB_OIT 파라미터 로드
        if (rootJson.contains("WB_OIT"))
        {
            WB_OIT WBParams{};
            const auto& oitJson = rootJson["WB_OIT"];
            WBParams.AlphaMode = oitJson.value("AlphaMode", 0);
            WBParams.DepthMode = oitJson.value("DepthMode", 0);
            WBParams.kAlpha = oitJson.value("kAlpha", 0.0f);
            WBParams.kDepth = oitJson.value("kDepth", 0.0f);
            WBParams.pAlpha = oitJson.value("pAlpha", 0.0f);

            pPreview->Set_WBParams(WBParams);
        }

        loadedPreset.isLoop = rootJson.value("IsLoop", false); // 디폴트 false

        const auto& d = loadedPreset.desc;
        const auto& j = rootJson["QuadDesc"];

        auto LoadVec3 = [](const nlohmann::json& j) -> _float3 {
            return _float3{ j[0].get<float>(), j[1].get<float>(), j[2].get<float>() };
            };
        auto LoadVec4 = [](const nlohmann::json& j) -> _float4 {
            return _float4{ j[0].get<float>(), j[1].get<float>(), j[2].get<float>(), j[3].get<float>() };
            };
        auto LoadVec2 = [](const nlohmann::json& j) -> _float2 {
            return _float2{ j[0].get<float>(), j[1].get<float>() };
            };

        auto& desc = loadedPreset.desc;
        desc.OriginMin = LoadVec3(j["OriginMin"]);
        desc.OriginMax = LoadVec3(j["OriginMax"]);
        desc.VelocityMin = LoadVec3(j["VelocityMin"]);
        desc.VelocityMax = LoadVec3(j["VelocityMax"]);
        desc.AccelMin = LoadVec3(j["AccelMin"]);
        desc.AccelMax = LoadVec3(j["AccelMax"]);
        desc.RotationMin = LoadVec3(j["RotationMin"]);
        desc.RotationMax = LoadVec3(j["RotationMax"]);
        desc.AngularVelMin = LoadVec3(j["AngularVelMin"]);
        desc.AngularVelMax = LoadVec3(j["AngularVelMax"]);
        desc.ColorMin = LoadVec4(j["ColorMin"]);
        desc.ColorMax = LoadVec4(j["ColorMax"]);
        desc.SizeMin = LoadVec2(j["SizeMin"]);
        desc.SizeMax = LoadVec2(j["SizeMax"]);
        desc.SpeedMin = j["SpeedMin"].get<float>();
        desc.SpeedMax = j["SpeedMax"].get<float>();
        desc.LifetimeMin = j["LifetimeMin"].get<float>();
        desc.LifetimeMax = j["LifetimeMax"].get<float>();

        if (rootJson.contains("SpriteUV"))
        {
            const auto& s = rootJson["SpriteUV"];
            auto& uv = loadedPreset.spriteUV;

            uv.m_bUseSpriteSheet = s.value("UseSpriteSheet", false);
            uv.m_iSpriteFrameX = s.value("FrameX", 0);
            uv.m_iSpriteFrameY = s.value("FrameY", 0);
            uv.m_iSpriteMaxX = s.value("MaxX", 1);
            uv.m_iSpriteMaxY = s.value("MaxY", 1);
            uv.m_fSpriteInterval = s.value("Interval", 0.0f);
            uv.m_vSpriteUVOffset = _float2(s["Offset"][0], s["Offset"][1]);
            uv.m_vSpriteUVScale = _float2(s["Scale"][0], s["Scale"][1]);
            uv.m_iActiveSRVIndex = s.value("ActiveSRVIndex", 0);
            uv.m_iNumSRVs = s.value("NumSRVs", 1);
            uv.m_iMaxValidFrameCount = s.value("MaxValidFrameCount", -1);
            loadedPreset.spriteUV = uv;
        }

        // BloomColor
        if (rootJson.contains("BloomColor"))
        {
            const auto& c = rootJson["BloomColor"];
            loadedPreset.bloomColor = _float4(c[0], c[1], c[2], c[3]);
        }

        // BloomStrength
        if (rootJson.contains("BloomStrength"))
        {
            loadedPreset.bloomStrength = rootJson["BloomStrength"].get<float>();
        }

        if (rootJson.contains("EmissiveStrength"))
        {
            loadedPreset.emissiveStrength = rootJson["EmissiveStrength"].get<float>();
        }

        if (rootJson.contains("UseLifeTime"))
        {
            loadedPreset.bUseLifeTime = rootJson["UseLifeTime"].get<bool>();
        }

        if (rootJson.contains("LifeTime"))
        {
            loadedPreset.fLifeTime = rootJson["LifeTime"].get<float>();
        }

        pPreview->Set_SpriteUV(loadedPreset.spriteUV);

        if (rootJson.contains("VertexType"))
            loadedPreset.eType = rootJson["VertexType"];

        pPreview->Set_VertexType(static_cast<CQuadParticle::QUAD_PARTICLE_VERTEX_TYPE>(loadedPreset.eType));

        outPresets.QuadPresets.push_back(loadedPreset);
        CGameInstance::GetInstance()->Add_DebugMessage("Loaded Quad Preset: " + To_String(loadedPreset.GameObjectname));


        if (rootJson.contains("InstanceCount") && pPreview)
        {
            pPreview->Resize_InstanceCount(rootJson["InstanceCount"].get<int>());
        }
    }
    catch (const std::exception& e)
    {
        CGameInstance::GetInstance()->Add_DebugMessage("Quad JSON load error: " + std::string(e.what()));
    }
    catch (...)
    {
        CGameInstance::GetInstance()->Add_DebugMessage("Unknown error during Quad JSON load: " + fullPath);
    }
}

void CEffectPresetSerializer::SaveJsonPreset_MeshEffect(const std::string& fileNameOnly, PresetStorage& outPresets, const shared_ptr<CMeshEffect_Preview>& pPreview)
{
    if (!pPreview)
        return;
    if (outPresets.MeshPresets.empty())
    {
        CGameInstance::GetInstance()->Add_DebugMessage("No MeshPresets to save.");
        return;
    }

    const NamedMeshPreset& preset = outPresets.MeshPresets.back(); // 가장 마지막 Preset 저장
    std::string fullPath = "../Bin/DataFiles/EffectPresets/" + fileNameOnly + ".json";
    std::filesystem::create_directories("../Bin/DataFiles/EffectPresets/");

    nlohmann::json j;
    j["GameObjectName"] = To_String(preset.GameObjectName);
    j["ModelComponentName"] = To_String(preset.ModelComponentName);
    j["TrackSpeed"] = preset.fTrackSpeed;
    j["ShaderPass"] = pPreview ? pPreview->Get_ShaderPass() : CMeshEffect_Preview::MESH_EFFECT_PASS::DEFAULT;
    j["IsLoop"] = pPreview ? pPreview->IsLoop() : false;

    auto WBParams = pPreview->Get_WBParams();
    j["WB_OIT"] =
    {
        { "AlphaMode", WBParams.AlphaMode },
        { "DepthMode", WBParams.DepthMode },
        { "kAlpha", WBParams.kAlpha },
        { "kDepth", WBParams.kDepth },
        { "pAlpha", WBParams.pAlpha }
    };

    for (const auto& meshTextures : preset.TextureComponentNamePerMesh)
    {
        std::vector<std::string> texList;
        for (const auto& tex : meshTextures)
        {
            if (!tex.empty()) // 빈 문자열은 저장하지 않음
                texList.push_back(To_String(tex));
        }
        j["TextureComponentNamePerMesh"].push_back(texList);
    }

    for (const auto& kf : preset.TransformKeyframes)
    {
        j["TransformKeyframes"].push_back({
            { "fTrackPosition", kf.fTrackPosition },
            { "vPosition", { kf.vPosition.x, kf.vPosition.y, kf.vPosition.z } },
            { "vScale", { kf.vScale.x, kf.vScale.y, kf.vScale.z } },
            { "vRotation", { kf.vRotation.x, kf.vRotation.y, kf.vRotation.z } },
            { "fAlpha", kf.fAlpha },
            { "easeType", static_cast<int>(kf.easeType) }
            });
    }

    for (const auto& meshKeys : preset.ChildTransformKeyframes)
    {
        nlohmann::json meshJson;
        for (const auto& kf : meshKeys)
        {
            meshJson.push_back({
                { "fTrackPosition", kf.fTrackPosition },
                { "vPosition", { kf.vPosition.x, kf.vPosition.y, kf.vPosition.z } },
                { "vScale", { kf.vScale.x, kf.vScale.y, kf.vScale.z } },
                { "vRotation", { kf.vRotation.x, kf.vRotation.y, kf.vRotation.z } },
                { "fAlpha", kf.fAlpha },
                { "easeType", static_cast<int>(kf.easeType) }
                });
        }
        j["ChildTransformKeyframes"].push_back(meshJson);
    }

    for (const auto& meshArr : preset.UVKeyframesPerMesh)
    {
        nlohmann::json meshJson;
        for (const auto& texArr : meshArr)
        {
            nlohmann::json texJson;
            for (const auto& uv : texArr)
            {
                texJson.push_back({
                    { "fTrackPosition", uv.fTrackPosition },
                    { "vOffset", { uv.vOffset.x, uv.vOffset.y } },
                    { "vScale", { uv.vScale.x, uv.vScale.y } },
                    { "fRotationZ", uv.fRotationZ },
                    { "easeType", static_cast<int>(uv.easeType) }
                    });
            }
            meshJson.push_back(texJson);
        }
        j["UVKeyframesPerMesh"].push_back(meshJson);
    }

    for (_uint i = 0; i < preset.GradientBrightColors.size(); ++i)
    {
        const auto& bright = preset.GradientBrightColors[i];
        const auto& dark = preset.GradientDarkColors[i];

        j["GradientBrightColors"].push_back({ bright.x, bright.y, bright.z });
        j["GradientDarkColors"].push_back({ dark.x, dark.y, dark.z });
    }

    for (const auto& tag : preset.AdditionalModelComponentName)
    {
        j["AdditionalModelComponentName"].push_back(To_String(tag));
    }

    // BloomColorPerMesh 저장
    for (const auto& color : preset.BloomColorPerMesh)
        j["BloomColorPerMesh"].push_back({ color.x, color.y, color.z, color.w });

    // BloomStrengthPerMesh 저장
    j["BloomStrengthPerMesh"] = preset.BloomStrengthPerMesh;
    j["EmissiveStrengthPerMesh"] = preset.EmissiveStrengthPerMesh;

    for (const auto& unit : pPreview->Get_TrailUnits())
    {
        json jt;
        jt["FollowMeshIdx"] = unit.followMeshIdx;

        // Trail desc
        jt["TrailLength"] = unit.desc.trailLength;
        jt["StartColor"] = { unit.desc.vStartColor.x, unit.desc.vStartColor.y, unit.desc.vStartColor.z, unit.desc.vStartColor.w };
        jt["EndColor"] = { unit.desc.vEndColor.x,   unit.desc.vEndColor.y,   unit.desc.vEndColor.z,   unit.desc.vEndColor.w };
        jt["Size"] = { unit.desc.vSize.x, unit.desc.vSize.y };
        jt["IsLoop"] = unit.desc.isLoop;

        // Bloom
        jt["BloomColor"] = { unit.vBloomColor.x, unit.vBloomColor.y, unit.vBloomColor.z, unit.vBloomColor.w };
        jt["BloomStrength"] = unit.fBloomStrength;

        j["TrailUnits"].push_back(jt);
    }


    try
    {
        std::ofstream out(fullPath);
        out << std::setw(4) << j;
        out.close();

        CGameInstance::GetInstance()->Add_DebugMessage("Saved MeshEffect JSON: " + fileNameOnly + ".json");
    }
    catch (const std::exception& e)
    {
        CGameInstance::GetInstance()->Add_DebugMessage("Failed to save MeshEffect JSON: " + std::string(e.what()));
    }
}

void CEffectPresetSerializer::LoadJsonPreset_MeshEffect(const std::string& fileNameOnly, PresetStorage& outPresets, const shared_ptr<CMeshEffect_Preview>& pPreview)
{
    if (!pPreview)
        return;
    std::string fullPath = "../Bin/DataFiles/EffectPresets/" + fileNameOnly + ".json";

    try
    {
        std::ifstream in(fullPath);
        if (!in.is_open())
        {
            CGameInstance::GetInstance()->Add_DebugMessage("Failed to open file: " + fullPath);
            return;
        }

        json j;
        in >> j;
        in.close();

        NamedMeshPreset loadedPreset;
        CJson_Manager::Load_WString(loadedPreset.GameObjectName, "GameObjectName", j);
        CJson_Manager::Load_WString(loadedPreset.ModelComponentName, "ModelComponentName", j);
        if (j.contains("TrackSpeed"))
            loadedPreset.fTrackSpeed = j["TrackSpeed"];

        if (j.contains("ShaderPass"))
            loadedPreset.ePass = static_cast<CMeshEffect_Preview::MESH_EFFECT_PASS>(j["ShaderPass"].get<int>());

        if (j.contains("IsLoop"))
            pPreview->Set_Loop(j["IsLoop"].get<bool>());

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

            pPreview->Set_WBParams(WBParams);
        }

        // TextureComponentNamePerMesh
        for (const auto& meshArr : j["TextureComponentNamePerMesh"])
        {
            std::vector<std::wstring> texList;
            for (const auto& texStr : meshArr)
                texList.push_back(To_WString(texStr.get<std::string>()));
            loadedPreset.TextureComponentNamePerMesh.push_back(texList);
        }

        // TransformKeyframes
        for (const auto& kf : j["TransformKeyframes"])
        {
            TransformKeyframe key;
            key.fTrackPosition = kf["fTrackPosition"];
            key.vPosition = _float3(kf["vPosition"][0], kf["vPosition"][1], kf["vPosition"][2]);
            key.vScale = _float3(kf["vScale"][0], kf["vScale"][1], kf["vScale"][2]);
            key.vRotation = _float3(kf["vRotation"][0], kf["vRotation"][1], kf["vRotation"][2]);
            key.fAlpha = kf.value("fAlpha", 1.f);
            key.easeType = static_cast<EaseType>(kf.value("easeType", 0));
            loadedPreset.TransformKeyframes.push_back(key);
        }

        if (j.contains("ChildTransformKeyframes"))
        {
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
                loadedPreset.ChildTransformKeyframes.push_back(meshKFs);
            }
        }

        // UVKeyframesPerMesh
        for (const auto& meshArr : j["UVKeyframesPerMesh"])
        {
            std::vector<std::vector<UVKeyframe>> texKeyframes;
            for (const auto& texArr : meshArr)
            {
                std::vector<UVKeyframe> keys;
                for (const auto& k : texArr)
                {
                    UVKeyframe key;
                    key.fTrackPosition = k["fTrackPosition"];
                    key.vOffset = _float2(k["vOffset"][0], k["vOffset"][1]);
                    key.vScale = _float2(k["vScale"][0], k["vScale"][1]);
                    key.fRotationZ = k["fRotationZ"];
                    keys.push_back(key);
                }
                texKeyframes.push_back(keys);
            }
            loadedPreset.UVKeyframesPerMesh.push_back(texKeyframes);
        }

        // GradientBrightColors
        if (j.contains("GradientBrightColors"))
        {
            for (const auto& col : j["GradientBrightColors"])
            {
                _float3 bright(col[0], col[1], col[2]);
                loadedPreset.GradientBrightColors.push_back(bright);
            }
        }
        else
        {
            _uint meshCount = static_cast<_uint>(loadedPreset.TextureComponentNamePerMesh.size());
            loadedPreset.GradientBrightColors.resize(meshCount, _float3(1.f, 0.f, 0.f)); // 기본 빨강
        }

        // GradientDarkColors
        if (j.contains("GradientDarkColors"))
        {
            for (const auto& col : j["GradientDarkColors"])
            {
                _float3 dark(col[0], col[1], col[2]);
                loadedPreset.GradientDarkColors.push_back(dark);
            }
        }
        else
        {
            _uint meshCount = static_cast<_uint>(loadedPreset.TextureComponentNamePerMesh.size());
            loadedPreset.GradientDarkColors.resize(meshCount, _float3(0.f, 0.f, 0.f)); // 기본 검정
        }

        if (pPreview)
        {
            const auto& brightList = loadedPreset.GradientBrightColors;
            const auto& darkList = loadedPreset.GradientDarkColors;

            for (_uint i = 0; i < brightList.size(); ++i)
            {
                _float3 bright = brightList[i];
                _float3 dark = (i < darkList.size()) ? darkList[i] : _float3(0.f, 0.f, 0.f);
                pPreview->Set_GradientColors(i, bright, dark);
            }
        }

        if (j.contains("BloomColorPerMesh"))
        {
            for (const auto& col : j["BloomColorPerMesh"])
            {
                _float4 color(col[0], col[1], col[2], col[3]);
                loadedPreset.BloomColorPerMesh.push_back(color);
            }
        }

        // BloomStrengthPerMesh 로드
        if (j.contains("BloomStrengthPerMesh"))
        {
            loadedPreset.BloomStrengthPerMesh = j["BloomStrengthPerMesh"].get<std::vector<float>>();
        }

        // EmissiveStrengthPerMesh 로드
        if (j.contains("EmissiveStrengthPerMesh"))
        {
            loadedPreset.EmissiveStrengthPerMesh = j["EmissiveStrengthPerMesh"].get<std::vector<float>>();
        }

        if (j.contains("AdditionalModelComponentName"))
        {
            for (const auto& str : j["AdditionalModelComponentName"])
            {
                loadedPreset.AdditionalModelComponentName.push_back(To_WString(str.get<std::string>()));
            }
        }

        outPresets.MeshPresets.push_back(loadedPreset);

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

                outPresets.MeshPresets.back().TrailUnits.push_back(unit);
            }
        }


        CGameInstance::GetInstance()->Add_DebugMessage("Loaded MeshEffect Preset: " + To_String(loadedPreset.GameObjectName));
    }
    catch (const std::exception& e)
    {
        CGameInstance::GetInstance()->Add_DebugMessage("MeshEffect JSON load error: " + std::string(e.what()));
    }
    catch (...)
    {
        CGameInstance::GetInstance()->Add_DebugMessage("Unknown error loading: " + fullPath);
    }
}

#endif
