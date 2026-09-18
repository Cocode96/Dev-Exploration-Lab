#include "Effect_Tool.h"
#include "GameInstance.h"
#include "Json_Manager.h"
#include "ImGui_Manager.h"
#include "Effect_Tool_Helper.h"
#ifndef EFFECT_TOOL
#include "Level_Loading.h"
#endif

#if defined(_DEBUG) || defined(EFFECT_TOOL)

void CEffect_Tool::Initialize()
{
    m_strName = "Effect Tool";
    m_pGameInstance = CGameInstance::GetInstance();

    Ready_MeshEffectPrototypeNames();
    m_ImageLibrary.Initialize();
    Ready_GameObject();

    m_MeshEditor.Initialize(m_pMeshEffectPreview, m_vecEffectMeshTags, m_ImageLibrary);

    m_TrailDesc.trailLength = 10;


#ifndef EFFECT_TOOL
    m_pGameInstance->RegisterEvent(L"Return_Logo_In_EffectTool", [&]()
        {
            if (FAILED(m_pGameInstance->Open_Level(LEVEL_EFFECT_TOOL,
                CLevel_Loading::Create(CImGui_Manager::GetInstance()->Get_Device(), CImGui_Manager::GetInstance()->Get_Context(), LEVEL_LOGO))))
                return;
        });
#endif
}

void CEffect_Tool::Update()
{
    if (!m_IsActive)
        return;

    if (m_pPresetPreview && !m_pPresetPreview->Is_Active() && m_bloopPreview)
    {
        ReplayPresetPreview();
    }


    if (m_pPresetPreview && m_pPresetPreview->Is_Active())
    {
        if(m_pPresetPreview->Is_Active())
            m_pPresetPreview->Priority_Update(m_pGameInstance->Get_TimeDelta());
        if (m_pPresetPreview->Is_Active())
            m_pPresetPreview->Update(m_pGameInstance->Get_TimeDelta());
        if (m_pPresetPreview->Is_Active())
            m_pPresetPreview->Last_Update(m_pGameInstance->Get_TimeDelta());
    }

#ifndef EFFECT_TOOL
    if (m_pGameInstance->Key_Down(DIK_F2))
    {
        m_pGameInstance->PushEvent(L"Return_Logo_In_EffectTool");
    }
#endif
}

void CEffect_Tool::Render_Toolbar()
{
    static const char* types[] = { "Point particles", "Quad particles", "Trail", "Mesh effect", "Preset package" };
    ImGui::TextDisabled("Editor");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(180);
    ImGui::Combo("##EffectType", &m_iEffectType, types, IM_ARRAYSIZE(types));
    if (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Space, false)) Replay_Selected();
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Header));
    if (ImGui::Button("Replay")) Replay_Selected();
    ImGui::PopStyleColor();
    ImGui::SameLine();
    if (ImGui::Button("Reset camera") && m_pCamera) m_pCamera->Reset_Camera();
    m_ImageLibrary.Render_Toolbar();
}

bool CEffect_Tool::Begin_PropertyGroup(const char* label, int section, bool open)
{
    return ImGui::CollapsingHeader(label, open && section == 0 ? ImGuiTreeNodeFlags_DefaultOpen : 0);
}

void CEffect_Tool::Replay_Selected()
{
    switch (m_iEffectType)
    {
    case 0:
        if (m_pPointParticlePreview)
        {
            auto uv = m_pPointParticlePreview->Get_SpriteUV();
            if (!uv.m_bUseSpriteSheet) { uv.m_iActiveSRVIndex = 0; m_pPointParticlePreview->Set_SpriteUV(uv); }
            m_pPointParticlePreview->Spawn_Particle(m_PointDesc, m_bLoop);
        }
        break;
    case 1: if (m_pQuadParticlePreview) m_pQuadParticlePreview->Spawn_Particle(m_QuadDesc, m_bLoop); break;
    case 2: if (m_pTrailParticlePreview) m_pTrailParticlePreview->Spawn_Particle(m_TrailDesc, static_cast<CTrailParticle::TRAIL_COMPUTE_PASS>(m_iTrailPass), *m_pTrailParticlePreview->Get_Transform()->Get_WorldMatrix_Ptr()); break;
    case 3: if (m_pMeshEffectPreview) m_pMeshEffectPreview->Respawn(); break;
    case 4: ReplayPresetPreview(); break;
    }
}

void CEffect_Tool::Apply_Image(const wstring& tag)
{
    if (m_iEffectType == 0 && m_pPointParticlePreview)
    {
        m_pPointParticlePreview->Replace_TextureComponent(tag);
        auto uv = m_pPointParticlePreview->Get_SpriteUV();
        uv.m_iNumSRVs = m_pPointParticlePreview->Get_NumSRVs();
        uv.m_iActiveSRVIndex = 0;
        m_pPointParticlePreview->Set_SpriteUV(uv);
    }
    else if (m_iEffectType == 1 && m_pQuadParticlePreview)
    {
        m_pQuadParticlePreview->Replace_TextureComponent(tag);
        auto uv = m_pQuadParticlePreview->Get_SpriteUV();
        uv.m_iNumSRVs = m_pQuadParticlePreview->Get_NumSRVs();
        uv.m_iActiveSRVIndex = 0;
        m_pQuadParticlePreview->Set_SpriteUV(uv);
    }
    else if (m_iEffectType == 3) m_MeshEditor.Apply_Texture(tag);
}

void CEffect_Tool::Render()
{
    if (!m_IsActive) return;
    static const char* types[] = { "Point particles", "Quad particles", "Trail", "Mesh effect", "Preset package" };
    if (ImGui::Begin("Properties"))
    {
#ifndef EFFECT_TOOL
        ImGui::Combo("Editor", &m_iEffectType, types, IM_ARRAYSIZE(types));
#endif
        ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark), "%s", types[m_iEffectType]);
        ImGui::Separator();
        if (m_iEffectType < 2)
        {
            ImGui::Button("Drop image to apply texture", ImVec2(-1, 32));
            wstring tag;
            if (CEffectImageLibrary::Accept_TextureDrop(tag)) Apply_Image(tag);
        }
        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.50f);
        switch (m_iEffectType)
        {
        case 0: ShowPointParticlePanel(); break;
        case 1: ShowQuadParticlePanel(); break;
        case 2: ShowTrailParticlePanel(); break;
        case 3: m_MeshEditor.Render(); break;
        case 4: ShowPresetPackagePanel(); break;
        }
        ImGui::PopItemWidth();
    }
    ImGui::End();
    switch (m_iEffectType)
    {
    case 0: ShowPointPresetManager(); break;
    case 1: ShowQuadPresetManager(); break;
    case 2: ShowTrailPresetManager(); break;
    case 4: ShowTriggerPresetPanel(); break;
    }
    PointParticleFocusOnOff();
#ifndef EFFECT_TOOL
    ShowModelAnimationContrller();
#endif
    const char* targets[] = { "Point", "Quad", nullptr, "Mesh texture slot", nullptr };
    m_ImageLibrary.Render(targets[m_iEffectType]);
    wstring selected;
    if (m_ImageLibrary.Consume_Selection(selected)) Apply_Image(selected);
    ImGui::Begin("Fog Settings", nullptr, ImGuiWindowFlags_NoFocusOnAppearing);
    static bool useFog = false;
    ImGui::Checkbox("Use Fog", &useFog);
    if (useFog) m_pGameInstance->Set_Fog(20.f, 40.f, 0.7f, _float4(0.f, 0.f, 0.f, 1.f));
    else m_pGameInstance->Set_Fog();
    ImGui::End();
}


void CEffect_Tool::Release()
{
    m_ImageLibrary.Release();
    m_pGameInstance = nullptr;
}

void CEffect_Tool::ShowPointParticlePanel()
{
    if (!m_pPointParticlePreview) return;
    static int iInstanceCount = 0;
    static float fAttributeScale = 1.f;
    if (!iInstanceCount) iInstanceCount = static_cast<int>(m_pPointParticlePreview->Get_InstanceCount());
    if (Begin_PropertyGroup("Emission", 0, true))
    {
        ImGui::TextDisabled("Instance Settings");

        ImGui::PushItemWidth(150);
        ImGui::SliderInt("Instance Count", &iInstanceCount, 1, 500);
        ImGui::SameLine();
        if (ImGui::Button("Apply##Instance"))
        {
            if (m_pPointParticlePreview)
                m_pPointParticlePreview->Resize_InstanceCount(iInstanceCount);
        }
        ImGui::PopItemWidth();


        ImGui::Spacing();
        ImGui::Separator();

        ImGui::TextDisabled("LifeTime");
        bool bUseLifeTime = m_pPointParticlePreview->Get_UseLifeTime();

        if (ImGui::Checkbox("Use LifeTime", &bUseLifeTime))
        {
            m_pPointParticlePreview->Set_UseLifeTime(bUseLifeTime);
        }

        if (bUseLifeTime)
        {
            float fLifeTime = m_pPointParticlePreview->Get_LifeTime();
            if (ImGui::SliderFloat("LifeTime", &fLifeTime, 0.0f, 10.0f, "%.2f"))
            {
                m_pPointParticlePreview->Set_LifeTime(fLifeTime);
            }
        }

        ImGui::Spacing();
        ImGui::Separator();
        // Lifetime
        ImGui::Spacing();
        ImGui::TextDisabled("Lifetime");
        ImGui::SliderFloat("Min##LifetimeMin", &m_PointDesc.lifetimeMin, 0.01f, 10.f, "%.2f");
        ImGui::SliderFloat("Max##LifetimeMax", &m_PointDesc.lifetimeMax, 0.01f, 10.f, "%.2f");


    }

    if (Begin_PropertyGroup("Movement", 1, true))
    {
        // Origin
        // Origin
        ImGui::TextDisabled("Origin");
        ImGui::DragFloat3("Origin Min", (float*)&m_PointDesc.OriginMin, 0.1f, -100.f, 100.f, "%.2f");
        ImGui::DragFloat3("Origin Max", (float*)&m_PointDesc.OriginMax, 0.1f, -100.f, 100.f, "%.2f");

        // Velocity
        ImGui::Spacing();
        ImGui::TextDisabled("Velocity");
        ImGui::DragFloat3("Velocity Min", (float*)&m_PointDesc.velocityMin, 0.1f, -100.f, 100.f, "%.2f");
        ImGui::DragFloat3("Velocity Max", (float*)&m_PointDesc.velocityMax, 0.1f, -100.f, 100.f, "%.2f");

        // Acceleration
        ImGui::Spacing();
        ImGui::TextDisabled("Acceleration");
        ImGui::DragFloat3("Accel Min", (float*)&m_PointDesc.accelerationMin, 0.1f, -100.f, 100.f, "%.2f");
        ImGui::DragFloat3("Accel Max", (float*)&m_PointDesc.accelerationMax, 0.1f, -100.f, 100.f, "%.2f");

        // Speed
        ImGui::Spacing();
        ImGui::TextDisabled("Speed");
        ImGui::SliderFloat("Min##SpeedMin", &m_PointDesc.speedMin, 0.0f, 100.f, "%.2f");
        ImGui::SliderFloat("Max##SpeedMax", &m_PointDesc.speedMax, 0.0f, 100.f, "%.2f");

        ImGui::Spacing();
        ImGui::Separator();

    }

    if (Begin_PropertyGroup("Color and size", 2, true))
    {
        // Color
        ImGui::Spacing();
        ImGui::TextDisabled("Color");
        ImGui::ColorEdit4("Start", (float*)&m_PointDesc.startColor);
        ImGui::ColorEdit4("End", (float*)&m_PointDesc.endColor);

        // Size
        ImGui::Spacing();
        ImGui::TextDisabled("Size");
        ImGui::DragFloat2("Start Size", (float*)&m_PointDesc.startSize, 0.01f, 0.f, 10.f, "%.2f");
        ImGui::DragFloat2("End Size", (float*)&m_PointDesc.endSize, 0.01f, 0.f, 10.f, "%.2f");


    }

    if (Begin_PropertyGroup("Material and transparency", 3, true))
    {
        bool bUseOrthoProjection = m_pPointParticlePreview->Get_UseOrthoProjection();
        bool bUseOrthoProjectionChanged = false;

        ImGui::TextDisabled("Projection Type");
        if (ImGui::Checkbox("Use Ortho Projection", &bUseOrthoProjection))
        {
            m_pPointParticlePreview->Set_UseOrthoProjection(bUseOrthoProjection);
            bUseOrthoProjectionChanged = true;
        }

        ImGui::Spacing();
        ImGui::Separator();

        // UI 출력
        ImGui::TextDisabled("Render Group");
        static const char* renderGroupOptions[] = {
            "RENDER_EFFECT",
            "RENDER_PRIORITY_2D_EFFECT"
        };

        Engine::RENDERGROUP eRenderGroup = m_pPointParticlePreview->Get_RenderGroup();
        int selectedIndex = 0;
        switch (eRenderGroup)
        {
        case Engine::RENDERGROUP::RENDER_EFFECT: selectedIndex = 0; break;
        case Engine::RENDERGROUP::RENDER_PRIORITY_2D_EFFECT: selectedIndex = 1; break;
        default: selectedIndex = 0; break;
        }

        if (ImGui::Combo("Render Group", &selectedIndex, renderGroupOptions, IM_ARRAYSIZE(renderGroupOptions)))
        {
            switch (selectedIndex)
            {
            case 0: m_pPointParticlePreview->Set_RenderGroup(Engine::RENDERGROUP::RENDER_EFFECT); break;
            case 1: m_pPointParticlePreview->Set_RenderGroup(Engine::RENDERGROUP::RENDER_PRIORITY_2D_EFFECT); break;
            default: m_pPointParticlePreview->Set_RenderGroup(Engine::RENDERGROUP::RENDER_EFFECT); break;
            }
        }


        ImGui::Spacing();
        ImGui::Separator();

        // Shader Pass 선택 UI
        ImGui::TextDisabled("Shader Pass");
        static const char* shaderPassNames[] = {
            "Default",
            "Grayscale Discard",
            "Grayscale Rainbow",
            "YAXIS_BILLBORD",
            "YAxisBillboardGrayscaleDiscard",
            "YAxisBillboardRGBWithGrayscaleDiscard",
            "OrthoBillboard",
            "OrthoBillboardGrayscaleDiscard",
            "OrthoBillboardWithGrayscaleDiscard",
            "OrthoBillboardNoParentPass",
            "OrthoBillboardGrayscaleDiscardNoParentPass",
            "OrthoBillboardRGBWithGrayscaleDiscardNoParentPass"
        };

        int currentPass = static_cast<int>(m_pPointParticlePreview->Get_ShaderPass());
        if (ImGui::Combo("Shader Pass", &currentPass, shaderPassNames, IM_ARRAYSIZE(shaderPassNames)))
        {
            m_pPointParticlePreview->Set_ShaderPass(static_cast<CPointParticle_Preview::POINT_PARTICLE_SHADER_PASS>(currentPass));
        }

        _float4 currentColor = m_pPointParticlePreview->Get_BloomColor();
        if (ImGui::ColorEdit4("Bloom Color", reinterpret_cast<float*>(&currentColor)))
        {
            m_pPointParticlePreview->Set_BloomColor(currentColor);
        }

        // Bloom 강도
        float currentStrength = m_pPointParticlePreview->Get_BloomStrength();
        if (ImGui::SliderFloat("Bloom Strength", &currentStrength, 0.f, 1.f))
        {
            m_pPointParticlePreview->Set_BloomStrength(currentStrength);
        }

        // Emissive 강도
        float currentEmissiveStrength = m_pPointParticlePreview->Get_EmissiveStrength();
        if (ImGui::SliderFloat("Emissive Strength", &currentEmissiveStrength, 0.f, 1.f))
        {
            m_pPointParticlePreview->Set_EmissiveStrength(currentEmissiveStrength);
        }

        {
            ImGui::Spacing();
            ImGui::Separator();

            WB_OIT wb = m_pPointParticlePreview->Get_WBParams();   // 현재 값

            ImGui::Spacing(); ImGui::Separator();
            ImGui::TextDisabled("WB-OIT Parameters");

            bool changed = false;

            // AlphaMode Combo
            static const char* alphaModes[] = { "Pow", "LinExp" };
            int alphaMode = wb.AlphaMode;
            changed |= ImGui::Combo("AlphaMode", &alphaMode, alphaModes, IM_ARRAYSIZE(alphaModes));
            wb.AlphaMode = alphaMode;

            // DepthMode Combo
            static const char* depthModes[] = { "None", "ExpDepth" };
            int depthMode = wb.DepthMode;
            changed |= ImGui::Combo("DepthMode", &depthMode, depthModes, IM_ARRAYSIZE(depthModes));
            wb.DepthMode = depthMode;

            // pAlpha: 0.1 ~ 65 (슬라이더 커브 감안해서 넉넉히 줌)
            changed |= ImGui::SliderFloat("pAlpha (Power)", &wb.pAlpha, 0.1f, 65.0f, "%.1f");

            // kAlpha: 0.0 ~ 30 (20 이상도 체감됨)
            changed |= ImGui::SliderFloat("kAlpha (Brightness Gain)", &wb.kAlpha, 0.0f, 30.0f, "%.1f");

            // kDepth: 0.0 ~ 10 (8~10 근방에서 급격한 감쇠 확인됨)
            changed |= ImGui::SliderFloat("kDepth (Distance Fade)", &wb.kDepth, 0.0f, 10.0f, "%.1f");

            if (changed)
            {
                m_pPointParticlePreview->Set_WBParams(wb);
            }
        }

        ImGui::Spacing();
        ImGui::Separator();

    }

    if (Begin_PropertyGroup("Scale all attributes", 0, false))
    {
        ImGui::TextDisabled("Attribute Scaling");

        ImGui::PushItemWidth(150);

        ImGui::SliderFloat("Scale Factor", &fAttributeScale, 0.1f, 5.0f, "%.2f");
        ImGui::SameLine();
        if (ImGui::Button("Apply##Scale"))
        {
            auto ScaleVec3 = [](auto& minVal, auto& maxVal, float scale) {
                minVal.x *= scale; minVal.y *= scale; minVal.z *= scale;
                maxVal.x *= scale; maxVal.y *= scale; maxVal.z *= scale;
                };
            auto ScaleFloat = [](auto& minVal, auto& maxVal, float scale) {
                minVal *= scale;
                maxVal *= scale;
                };

            auto ScaleFloat2 = [](auto& minVal, auto& maxVal, float scale) {
                minVal.x *= scale; minVal.y *= scale;
                maxVal.x *= scale; maxVal.y *= scale;
                };

            ScaleVec3(m_PointDesc.OriginMin, m_PointDesc.OriginMax, fAttributeScale);
            ScaleVec3(m_PointDesc.velocityMin, m_PointDesc.velocityMax, fAttributeScale);
            ScaleVec3(m_PointDesc.accelerationMin, m_PointDesc.accelerationMax, fAttributeScale);

            ScaleFloat(m_PointDesc.lifetimeMin, m_PointDesc.lifetimeMax, fAttributeScale);
            ScaleFloat2(m_PointDesc.startSize, m_PointDesc.endSize, fAttributeScale);
            ScaleFloat(m_PointDesc.speedMin, m_PointDesc.speedMax, fAttributeScale);

            fAttributeScale = 1.0f;
        }
        ImGui::PopItemWidth();

        ImGui::Spacing();
        ImGui::Separator();


    }

    if (Begin_PropertyGroup("Texture and sprite UV", 4))
        ShowPointSpriteUVEditor();
    ImGui::Separator();
        ImGui::TextDisabled("Actions");

        ImGui::Checkbox("Loop", &m_bLoop);  // Loop 설정 토글


        // Spawn 버튼 색상 조정 (차분한 연녹색 계열)


        if (ImGui::Button("Spawn Particles")
#ifndef EFFECT_TOOL
            || (!ImGui::GetIO().WantTextInput && m_pGameInstance->Key_Down(DIK_SPACE))
#endif
        )
        {
            auto spriteUV = m_pPointParticlePreview->Get_SpriteUV();
            if (!spriteUV.m_bUseSpriteSheet)
            {
                spriteUV.m_iActiveSRVIndex = 0;
                m_pPointParticlePreview->Set_SpriteUV(spriteUV);
            }

            m_pPointParticlePreview->Spawn_Particle(m_PointDesc, m_bLoop);
        }


        ImGui::SameLine();

        // Reset 버튼 색상 조정 (어두운 붉은 계열)


        if (ImGui::Button("Reset Particles"))
        {
            CPointParticle::POINT_PARTICLE_DESC defaultDesc{};
            SpriteUV defaultSpriteUV{};
            WB_OIT defaultWB{};
            m_bLoop = false;
            m_PointDesc = defaultDesc; // 초기화

            // 3. UI 관련 static 변수 초기화
            m_pPointParticlePreview->Set_SpriteUV(defaultSpriteUV);
            iInstanceCount = static_cast<int>(m_pPointParticlePreview->Get_InstanceCount()); // 최신화
            fAttributeScale = 1.0f;

            // ShaderPass도 초기화 (선택사항)
            m_pPointParticlePreview->Set_ShaderPass(CPointParticle_Preview::POINT_PARTICLE_SHADER_PASS::POINT_PASS_UPDATE);
            m_pPointParticlePreview->Set_BloomColor({ 1.f, 1.f, 1.f, 1.f });
            m_pPointParticlePreview->Set_BloomStrength(0.f);
            m_pPointParticlePreview->Set_WBParams(defaultWB);
            m_pPointParticlePreview->Spawn_Particle(defaultDesc, m_bLoop);
        }

}


void CEffect_Tool::ShowQuadParticlePanel()
{
    if (!m_pQuadParticlePreview) return;
    static int iQuadInstanceCount = 100;
    static float fAttributeScale = 1.f;
        auto Header = [](const char* label) {
            ImGui::Spacing();
            ImGui::TextDisabled("%s", label);
            };
    if (Begin_PropertyGroup("Emission", 0, true))
    {
        ImGui::TextDisabled("Instance Settings");


        ImGui::PushItemWidth(150);
        ImGui::SliderInt("Instance Count##Quad", &iQuadInstanceCount, 1, 1000);
        ImGui::SameLine();
        if (ImGui::Button("Apply##QuadInstance"))
        {
            m_pQuadParticlePreview->Resize_InstanceCount(iQuadInstanceCount);
        }
        ImGui::PopItemWidth();


        ImGui::Spacing();
        ImGui::Separator();

        // === Attribute Scaling ===
        ImGui::TextDisabled("LifeTime");
        bool bUseLifeTime = m_pQuadParticlePreview->Get_UseLifeTime();

        if (ImGui::Checkbox("Use LifeTime", &bUseLifeTime))
        {
            m_pQuadParticlePreview->Set_UseLifeTime(bUseLifeTime);
        }

        if (bUseLifeTime)
        {
            float fLifeTime = m_pQuadParticlePreview->Get_LifeTime();
            if (ImGui::SliderFloat("LifeTime", &fLifeTime, 0.0f, 10.0f, "%.2f"))
            {
                m_pQuadParticlePreview->Set_LifeTime(fLifeTime);
            }
        }

        ImGui::Spacing();
        ImGui::Separator();

        Header("Lifetime");
        ImGui::SliderFloat("Lifetime Min", &m_QuadDesc.LifetimeMin, 0.01f, 10.f);
        ImGui::SliderFloat("Lifetime Max", &m_QuadDesc.LifetimeMax, 0.01f, 10.f);


    }

    if (Begin_PropertyGroup("Movement", 1, true))
    {


        Header("Origin");
        ImGui::DragFloat3("Origin Min", (float*)&m_QuadDesc.OriginMin, 0.1f);
        ImGui::DragFloat3("Origin Max", (float*)&m_QuadDesc.OriginMax, 0.1f);

        Header("Velocity");
        ImGui::DragFloat3("Velocity Min", (float*)&m_QuadDesc.VelocityMin, 0.1f);
        ImGui::DragFloat3("Velocity Max", (float*)&m_QuadDesc.VelocityMax, 0.1f);

        Header("Acceleration");
        ImGui::DragFloat3("Accel Min", (float*)&m_QuadDesc.AccelMin, 0.1f);
        ImGui::DragFloat3("Accel Max", (float*)&m_QuadDesc.AccelMax, 0.1f);

        Header("Rotation");

        XMFLOAT3 degRotMin = {
            XMConvertToDegrees(m_QuadDesc.RotationMin.x),
            XMConvertToDegrees(m_QuadDesc.RotationMin.y),
            XMConvertToDegrees(m_QuadDesc.RotationMin.z)
        };
        XMFLOAT3 degRotMax = {
            XMConvertToDegrees(m_QuadDesc.RotationMax.x),
            XMConvertToDegrees(m_QuadDesc.RotationMax.y),
            XMConvertToDegrees(m_QuadDesc.RotationMax.z)
        };

        if (ImGui::DragFloat3("Rot Min (deg)", &degRotMin.x, 1.0f))
            m_QuadDesc.RotationMin = {
                XMConvertToRadians(degRotMin.x),
                XMConvertToRadians(degRotMin.y),
                XMConvertToRadians(degRotMin.z)
        };
        if (ImGui::DragFloat3("Rot Max (deg)", &degRotMax.x, 1.0f))
            m_QuadDesc.RotationMax = {
                XMConvertToRadians(degRotMax.x),
                XMConvertToRadians(degRotMax.y),
                XMConvertToRadians(degRotMax.z)
        };

        Header("Angular Velocity");

        XMFLOAT3 degAngVelMin = {
            XMConvertToDegrees(m_QuadDesc.AngularVelMin.x),
            XMConvertToDegrees(m_QuadDesc.AngularVelMin.y),
            XMConvertToDegrees(m_QuadDesc.AngularVelMin.z)
        };
        XMFLOAT3 degAngVelMax = {
            XMConvertToDegrees(m_QuadDesc.AngularVelMax.x),
            XMConvertToDegrees(m_QuadDesc.AngularVelMax.y),
            XMConvertToDegrees(m_QuadDesc.AngularVelMax.z)
        };

        if (ImGui::DragFloat3("AngVel Min (deg)", &degAngVelMin.x, 1.0f))
            m_QuadDesc.AngularVelMin = {
                XMConvertToRadians(degAngVelMin.x),
                XMConvertToRadians(degAngVelMin.y),
                XMConvertToRadians(degAngVelMin.z)
        };
        if (ImGui::DragFloat3("AngVel Max (deg)", &degAngVelMax.x, 1.0f))
            m_QuadDesc.AngularVelMax = {
                XMConvertToRadians(degAngVelMax.x),
                XMConvertToRadians(degAngVelMax.y),
                XMConvertToRadians(degAngVelMax.z)
        };

        Header("Speed");
        ImGui::SliderFloat("Speed Min", &m_QuadDesc.SpeedMin, 0.f, 100.f);
        ImGui::SliderFloat("Speed Max", &m_QuadDesc.SpeedMax, 0.f, 100.f);


    }

    if (Begin_PropertyGroup("Color and size", 2, true))
    {
        Header("Color");
        ImGui::ColorEdit4("Color Min", (float*)&m_QuadDesc.ColorMin);
        ImGui::ColorEdit4("Color Max", (float*)&m_QuadDesc.ColorMax);

        Header("Size");
        ImGui::DragFloat2("Size Min", (float*)&m_QuadDesc.SizeMin, 0.01f);
        ImGui::DragFloat2("Size Max", (float*)&m_QuadDesc.SizeMax, 0.01f);


    }

    if (Begin_PropertyGroup("Material and transparency", 3, true))
    {
        ImGui::TextDisabled("Vertex Type");
        static const char* VertexTypeNames[] = {
            "Single",
            "Cross"
        };
        int currentVertexType = static_cast<int>(m_pQuadParticlePreview->Get_VertexType());
        if (ImGui::Combo("Vertex Type", &currentVertexType, VertexTypeNames, IM_ARRAYSIZE(VertexTypeNames)))
        {
            m_pQuadParticlePreview->Set_VertexType(static_cast<CQuadParticle::QUAD_PARTICLE_VERTEX_TYPE>(currentVertexType));
        }

        ImGui::Spacing();
        ImGui::Separator();

        // Shader Pass 선택 UI
        ImGui::TextDisabled("Shader Pass");
        static const char* shaderPassNames[] = {
            "Default",
            "Grayscale Discard",
            "Grayscale Rainbow",
            "DefaultPassWitRotation",
            "GrayscaleDiscardWitRotationPass",
            "RGBWithGrayscaleDiscardWitRotationPass"
        };
        int currentPass = static_cast<int>(m_pQuadParticlePreview->Get_ShaderPass());
        if (ImGui::Combo("Shader Pass", &currentPass, shaderPassNames, IM_ARRAYSIZE(shaderPassNames)))
        {
            m_pQuadParticlePreview->Set_ShaderPass(static_cast<CQuadParticle_Preview::QUAD_PARTICLE_SHADER_PASS>(currentPass));
        }

        _float4 currentColor = m_pQuadParticlePreview->Get_BloomColor();
        if (ImGui::ColorEdit4("Bloom Color", reinterpret_cast<float*>(&currentColor)))
        {
            m_pQuadParticlePreview->Set_BloomColor(currentColor);
        }

        // Bloom 강도
        float currentStrength = m_pQuadParticlePreview->Get_BloomStrength();
        if (ImGui::SliderFloat("Bloom Strength", &currentStrength, 0.f, 1.f))
        {
            m_pQuadParticlePreview->Set_BloomStrength(currentStrength);
        }

        float currentEmissiveStrength = m_pQuadParticlePreview->Get_EmissiveStrength();
        if (ImGui::SliderFloat("Emissive Strength", &currentEmissiveStrength, 0.f, 1.f))
        {
            m_pQuadParticlePreview->Set_EmissiveStrength(currentEmissiveStrength);
        }


        {
            ImGui::Spacing();
            ImGui::Separator();

            WB_OIT wb = m_pQuadParticlePreview->Get_WBParams();   // 현재 값

            ImGui::Spacing(); ImGui::Separator();
            ImGui::TextDisabled("WB-OIT Parameters");

            bool changed = false;

            // AlphaMode Combo
            static const char* alphaModes[] = { "Pow", "LinExp" };
            int alphaMode = wb.AlphaMode;
            changed |= ImGui::Combo("AlphaMode", &alphaMode, alphaModes, IM_ARRAYSIZE(alphaModes));
            wb.AlphaMode = alphaMode;

            // DepthMode Combo
            static const char* depthModes[] = { "None", "ExpDepth" };
            int depthMode = wb.DepthMode;
            changed |= ImGui::Combo("DepthMode", &depthMode, depthModes, IM_ARRAYSIZE(depthModes));
            wb.DepthMode = depthMode;

            // pAlpha: 0.1 ~ 65 (슬라이더 커브 감안해서 넉넉히 줌)
            changed |= ImGui::SliderFloat("pAlpha (Power)", &wb.pAlpha, 0.1f, 65.0f, "%.1f");

            // kAlpha: 0.0 ~ 30 (20 이상도 체감됨)
            changed |= ImGui::SliderFloat("kAlpha (Brightness Gain)", &wb.kAlpha, 0.0f, 30.0f, "%.1f");

            // kDepth: 0.0 ~ 10 (8~10 근방에서 급격한 감쇠 확인됨)
            changed |= ImGui::SliderFloat("kDepth (Distance Fade)", &wb.kDepth, 0.0f, 10.0f, "%.1f");

            if (changed)
            {
                m_pQuadParticlePreview->Set_WBParams(wb);
            }
        }

        ImGui::Spacing();
        ImGui::Separator();

    }

    if (Begin_PropertyGroup("Scale all attributes", 0, false))
    {
        ImGui::TextDisabled("Attribute Scaling");

        ImGui::PushItemWidth(150);
        ImGui::SliderFloat("Scale Factor##Quad", &fAttributeScale, 0.1f, 5.0f, "%.2f");
        ImGui::SameLine();
        if (ImGui::Button("Apply##QuadScale"))
        {
            auto ScaleVec3 = [](XMFLOAT3& val, float scale) {
                XMVECTOR v = XMLoadFloat3(&val);
                v = XMVectorScale(v, scale);
                XMStoreFloat3(&val, v);
                };

            auto ScaleFloat2 = [](XMFLOAT2& minVal, XMFLOAT2& maxVal, float scale) {
                minVal.x *= scale; minVal.y *= scale;
                maxVal.x *= scale; maxVal.y *= scale;
                };

            ScaleVec3(m_QuadDesc.OriginMin, fAttributeScale);
            ScaleVec3(m_QuadDesc.OriginMax, fAttributeScale);
            ScaleVec3(m_QuadDesc.VelocityMin, fAttributeScale);
            ScaleVec3(m_QuadDesc.VelocityMax, fAttributeScale);
            ScaleVec3(m_QuadDesc.AccelMin, fAttributeScale);
            ScaleVec3(m_QuadDesc.AccelMax, fAttributeScale);
            ScaleVec3(m_QuadDesc.AngularVelMin, fAttributeScale);
            ScaleVec3(m_QuadDesc.AngularVelMax, fAttributeScale);
            ScaleVec3(m_QuadDesc.RotationMin, fAttributeScale);
            ScaleVec3(m_QuadDesc.RotationMax, fAttributeScale);

            ScaleFloat2(m_QuadDesc.SizeMin, m_QuadDesc.SizeMax, fAttributeScale);
            m_QuadDesc.LifetimeMin *= fAttributeScale;
            m_QuadDesc.LifetimeMax *= fAttributeScale;
            m_QuadDesc.SpeedMin *= fAttributeScale;
            m_QuadDesc.SpeedMax *= fAttributeScale;

            fAttributeScale = 1.0f;
        }
        ImGui::PopItemWidth();

        ImGui::Spacing();
        ImGui::Separator();

    }

    if (Begin_PropertyGroup("Texture and sprite UV", 4))
        ShowQuadSpriteUVEditor();
    ImGui::Separator();
        ImGui::Checkbox("Loop", &m_bLoop);

        // === Actions ===

        if (ImGui::Button("Spawn Quad Particles")
#ifndef EFFECT_TOOL
            || (!ImGui::GetIO().WantTextInput && m_pGameInstance->Key_Down(DIK_SPACE))
#endif
        )
            m_pQuadParticlePreview->Spawn_Particle(m_QuadDesc, m_bLoop);


        ImGui::SameLine();

        if (ImGui::Button("Reset Quad Particles"))
        {
            iQuadInstanceCount = 100;
            fAttributeScale = 1.0f;
            CQuadParticle::QUAD_PARTICLE_DESC desc = {};
            m_pQuadParticlePreview->Set_ShaderPass(CQuadParticle_Preview::QUAD_PARTICLE_SHADER_PASS::QUAD_PASS_UPDATE);
            m_pQuadParticlePreview->Set_BloomColor({ 1.f, 1.f, 1.f, 1.f });
            m_pQuadParticlePreview->Set_BloomStrength(0.f);
            m_pQuadParticlePreview->Resize_InstanceCount(iQuadInstanceCount);
            m_pQuadParticlePreview->Spawn_Particle(desc, m_bLoop);
            m_pGameInstance->Add_DebugMessage("Reset: Quad Particle parameters restored to defaults.");
        }

}


void CEffect_Tool::ShowTrailParticlePanel()
{
    if (ImGui::CollapsingHeader("Trail settings", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark), "Trail Particle Settings");

        const char* passTypes[] = { "Update", "ReSpawn" };
        ImGui::Combo("Compute Pass", &m_iTrailPass, passTypes, IM_ARRAYSIZE(passTypes));
        CTrailParticle::TRAIL_COMPUTE_PASS selectedPass = static_cast<CTrailParticle::TRAIL_COMPUTE_PASS>(m_iTrailPass);

        ImGui::Separator();

        _float4 currentColor = m_pTrailParticlePreview->Get_BloomColor();
        if (ImGui::ColorEdit4("Bloom Color", reinterpret_cast<float*>(&currentColor)))
        {
            m_pTrailParticlePreview->Set_BloomColor(currentColor);
        }

        // Bloom 강도
        float currentStrength = m_pTrailParticlePreview->Get_BloomStrength();
        if (ImGui::SliderFloat("Bloom Strength", &currentStrength, 0.f, 1.f))
        {
            m_pTrailParticlePreview->Set_BloomStrength(currentStrength);
        }

        ImGui::Separator();

        // === TrailDesc 입력 UI ===
        ImGui::SliderInt("Trail Length", (int*)&m_TrailDesc.trailLength, 2, 256);

        //ImGui::Checkbox("Loop Trail", &m_TrailDesc.isLoop);
        ImGui::SliderFloat("Max Lifetime", &m_TrailDesc.fMaxLifetime, 0.01f, 10.0f);

        ImGui::DragFloat2("Size (Start, End)", reinterpret_cast<float*>(&m_TrailDesc.vSize), 0.01f, 0.f, 5.f);
        ImGui::SliderFloat("Width Fade Curve", &m_TrailDesc.widthFadeCurve, 0.01f, 5.0f);
        ImGui::SliderFloat("Alpha Fade Curve", &m_TrailDesc.alphaFadeCurve, 0.01f, 5.0f);

        ImGui::ColorEdit4("Start Color", reinterpret_cast<float*>(&m_TrailDesc.vStartColor));
        ImGui::ColorEdit4("End Color", reinterpret_cast<float*>(&m_TrailDesc.vEndColor));

        ImGui::Spacing();

        // === Spawn / Reset ===

        if (ImGui::Button("Spawn Trail Particles"))
        {
            if (m_pTrailParticlePreview)
                m_pTrailParticlePreview->Spawn_Particle(m_TrailDesc, selectedPass, *m_pTrailParticlePreview->Get_Transform()->Get_WorldMatrix_Ptr());
        }


        ImGui::SameLine();

        if (ImGui::Button("Reset Trail Particles"))
        {
            if (m_pTrailParticlePreview)
                m_pTrailParticlePreview->Spawn_Particle(m_TrailDesc, selectedPass, *m_pTrailParticlePreview->Get_Transform()->Get_WorldMatrix_Ptr());
        }

    }
}

void CEffect_Tool::ShowPresetPackagePanel()
{
    /* 0. 툴바 ----------------------------------------------------------------- */
    static char filterTxt[64]{};
    ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark), "Effect Package Browser");
    ImGui::SameLine();

    if (ImGui::Button("Reload"))
    {
        DiscoverAllPackages(L"../Bin/DataFiles/EffectPresets/");
        filterTxt[0] = '\0';
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150);
    ImGui::InputTextWithHint("Search File : ", "file name...", filterTxt, IM_ARRAYSIZE(filterTxt));
    ImGui::Separator();

    /* 1. 패키지 리스트 --------------------------------------------------------- */
    ImGui::BeginChild("PackageList", ImVec2(0, 400), true);

    static std::vector<int> visible;
    visible.clear();  visible.reserve(m_allPackages.size());

    for (int i = 0; i < (int)m_allPackages.size(); ++i)
    {
        bool matched = false;

        if (!*filterTxt || StrStrIA(To_String(m_allPackages[i].mainName).c_str(), filterTxt))
        {
            matched = true;
        }
        else
        {
            // 2. 각 서브이펙트의 파일 이름 검사
            for (const auto& effect : m_allPackages[i].effects)
            {
                std::string filename = std::filesystem::path(effect.filePath).filename().string();
                if (StrStrIA(filename.c_str(), filterTxt))
                {
                    matched = true;
                    break;
                }
            }
        }

        if (matched)
            visible.push_back(i);
    }

    if (ImGui::BeginTable("PkgTable", 1,
        ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV))
    {
        ImGuiListClipper clip; clip.Begin((int)visible.size());
        while (clip.Step())
        {
            for (int n = clip.DisplayStart; n < clip.DisplayEnd; ++n)
            {
                int idx = visible[n];
                bool sel = (idx == m_selectedPackage);

                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                if (ImGui::Selectable(To_String(m_allPackages[idx].mainName).c_str(), sel))
                {
                    m_selectedPackage = idx;
                    m_workingPreset = m_allPackages[idx].effects;   // 깊은 복사
                }
            }
        }
        clip.End();
        ImGui::EndTable();
    }
    ImGui::EndChild();

    /* 2. 서브-이펙트 테이블 ---------------------------------------------------- */
    //ImGui::SameLine();
    ImGui::BeginChild("SubPanel", ImVec2(0, 400), true);

    if (!m_workingPreset.empty() &&
        ImGui::BeginTable("SubTable", 3,
            ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit |
            ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_Borders))
    {
        ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_NoResize, 60);
        ImGui::TableSetupColumn("File", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Delay", ImGuiTableColumnFlags_NoResize, 70);
        ImGui::TableHeadersRow();

        ImGuiListClipper clip2; clip2.Begin((int)m_workingPreset.size());
        while (clip2.Step())
        {
            for (int row = clip2.DisplayStart; row < clip2.DisplayEnd; ++row)
            {
                auto& e = m_workingPreset[row];
                ImGui::PushID(row);

                ImGui::TableNextRow();

                /* 0 : Type */
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(e.type.c_str());

                /* 1 : File (경로 제거) */
                ImGui::TableSetColumnIndex(1);
                std::string filename = std::filesystem::path(e.filePath).filename().string();
                ImGui::TextUnformatted(filename.c_str());

                ImGui::TableSetColumnIndex(2);
                ImGui::SetNextItemWidth(-FLT_MIN);
                bool delayEdited = ImGui::DragFloat("##delay", &e.delay, 0.05f, 0.f, 10.f, "%.2f");

                if (delayEdited && ImGui::IsItemDeactivatedAfterEdit()) {
                    ReplayPresetPreview();  // 딜레이 수정 후 마우스 뗐을 때만 실행
                }

                ImGui::PopID();
            }
        }
        clip2.End();
        ImGui::EndTable();
    }

    ImGui::EndChild();   // SubPanel

    /* 3. Play / Apply 버튼 ----------------------------------------------------- */
    ImGui::Spacing();
    ImGui::Separator();


    if (ImGui::Checkbox("Loop Preview", &m_bloopPreview))
    {

    }

    ImGui::Separator();
    if (ImGui::Button("Play Preview") || ImGui::IsKeyPressed(ImGuiKey_Space))
    {
        // 재생 : 현재 m_workingPreset 값을 사용해서 이펙트 스폰
        ReplayPresetPreview();        // 구현부 내부에서 duration·delay 사용
    }
    ImGui::SameLine();
    if (ImGui::Button("Stop Preview"))
    {
        if (m_pPresetPreview)
        {
            m_pPresetPreview->Set_Active(false);  // 이펙트 끄기
            ///m_pPresetPreview.reset();             // 완전히 제거 (optional)
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Apply (save to JSON)") || (m_pGameInstance->Key_Pressing(DIK_LCONTROL) && m_pGameInstance->Key_Down(DIK_S)))
    {
        // 저장 : 각 서브효과 JSON 파일의 delay/duration 값을 갱신
        if (ApplyPresetDelay(m_workingPreset))        // 성공 시 true 반환하도록
            m_pGameInstance->Add_DebugMessage("[EffectTool] preset saved");
        else
            m_pGameInstance->Add_DebugMessage("[EffectTool] save failed");
    }
}

void CEffect_Tool::ShowTriggerPresetPanel()
{
    ImGui::Begin("Trigger Preset Creator");

    static bool bTriggerOnce = true;
    static std::string onEnter = "Non";
    static std::string onStay = "Non";
    static std::string onExit = "Non";

    static std::string selectedSlot = "OnEnter";
    static char presetName[64] = "TriggerPreset_MyEvent";
    static char searchFilter[128] = "";

    // 1. Trigger 옵션
    ImGui::Checkbox("Trigger Once", &bTriggerOnce);

    ImGui::Text("OnEnter: %s", onEnter.c_str());
    ImGui::Text("Stay: %s", onStay.c_str());
    ImGui::Text("Exit: %s", onExit.c_str());

    // 2. 슬롯 선택
    const char* slots[] = { "OnEnter", "Stay", "Exit" };
    static int slotIdx = 0;
    ImGui::Combo("Assign To", &slotIdx, slots, IM_ARRAYSIZE(slots));
    selectedSlot = slots[slotIdx];

    ImGui::Separator();
    ImGui::InputText("Search Preset", searchFilter, IM_ARRAYSIZE(searchFilter));
    ImGui::Text("Effect Presets:");

    static std::vector<std::string> presetFiles;
    presetFiles.clear();

    for (const auto& entry : std::filesystem::directory_iterator("../Bin/DataFiles/EffectPresets/Package/"))
    {
        if (entry.path().extension() == ".json")
        {
            std::string filename = entry.path().filename().string();

            // 필터가 비어있거나 포함되어 있을 경우만 push
            if (strlen(searchFilter) == 0 ||
                filename.find(searchFilter) != std::string::npos)
            {
                presetFiles.push_back(filename);
            }
        }
    }

    // 3. 프리셋 목록
    ImGui::BeginChild("EffectPresetList", ImVec2(0, 300), true);
    for (int i = 0; i < presetFiles.size(); ++i)
    {
        const std::string& name = presetFiles[i];
        if (ImGui::Selectable(name.c_str()))
        {
            if (selectedSlot == "OnEnter")
                onEnter = name;
            else if (selectedSlot == "Stay")
                onStay = name;
            else if (selectedSlot == "Exit")
                onExit = name;
        }
    }
    ImGui::EndChild();

    ImGui::Separator();
    ImGui::InputText("Save Name", presetName, IM_ARRAYSIZE(presetName));

    // 4. 저장 버튼
    if (ImGui::Button("Save TriggerPreset"))
    {
        auto StripPrefixAndExt = [](const std::string& filename) -> std::string
        {
            std::string name = filename;

            // 확장자 제거
            size_t dotPos = name.find_last_of('.');
            if (dotPos != std::string::npos)
                name = name.substr(0, dotPos);

            // 접두사 제거
            const std::string prefix = "EffectPreset_";
            if (name.find(prefix) == 0)
                name = name.substr(prefix.length());

            return name;
        };

        nlohmann::json j;
        j["TriggerOnce"] = bTriggerOnce;
        j["TriggerEffect"]["OnEnter"] = StripPrefixAndExt(onEnter);
        j["TriggerEffect"]["Stay"] = StripPrefixAndExt(onStay);
        j["TriggerEffect"]["Exit"] = StripPrefixAndExt(onExit);

        std::filesystem::create_directories("../Bin/DataFiles/EffectPresets/TriggerPackage/");
        std::string fullPath = "../Bin/DataFiles/EffectPresets/TriggerPackage/";
        fullPath += presetName;
        fullPath += ".json";

        std::ofstream out(fullPath);
        out << std::setw(4) << j;
        out.close();

        m_pGameInstance->Add_DebugMessage("TriggerPreset Saved: " + std::string(presetName));
    }

    ImGui::End();
}

#ifndef EFFECT_TOOL
void CEffect_Tool::ShowModelAnimationContrller()
{
    ImGui::Begin("Effect Tool Player Animation Controll");

    if (m_pPlayer)
    {
        int& modelIndex = m_pPlayer->Get_ModelIndex();  // 내부 값 참조
        int& animIndex = m_pPlayer->Get_AnimationIndex();

        int maxModel = static_cast<int>(m_pPlayer->Get_ModelNames().size()) - 1;
        int maxAnim = static_cast<int>(m_pPlayer->Get_Model()->Get_Animations().size()) - 1;

        ImGui::SeparatorText("Model");

        bool bModelChanged = false;

        if (ImGui::ArrowButton("##modelPrev", ImGuiDir_Left))
        {
            modelIndex = std::max(0, modelIndex - 1);
            bModelChanged = true;
        }

        ImGui::SameLine();
        if (ImGui::InputInt("Model Index", &modelIndex))
        {
            modelIndex = std::clamp(modelIndex, 0, maxModel);
            bModelChanged = true;
        }

        ImGui::SameLine();
        if (ImGui::ArrowButton("##modelNext", ImGuiDir_Right))
        {
            modelIndex = std::min(maxModel, modelIndex + 1);
            bModelChanged = true;
        }

        if (bModelChanged)
        {
            m_pPlayer->Change_Model(modelIndex);
            animIndex = 0;  // 애니메이션 초기화
            m_pPlayer->Set_AnimationIndex(animIndex);
        }

        ImGui::Text("Current Model: %s", To_String(m_pPlayer->Get_ModelNames()[modelIndex]).c_str());

        ImGui::SeparatorText("Animation");

        bool bAnimChanged = false;

        if (ImGui::ArrowButton("##animPrev", ImGuiDir_Up))
        {
            animIndex = std::max(0, animIndex - 1);
            bAnimChanged = true;
        }

        ImGui::SameLine();
        if (ImGui::InputInt("Anim Index", &animIndex))
        {
            animIndex = std::clamp(animIndex, 0, maxAnim);
            bAnimChanged = true;
        }

        ImGui::SameLine();
        if (ImGui::ArrowButton("##animNext", ImGuiDir_Down))
        {
            animIndex = std::min(maxAnim, animIndex + 1);
            bAnimChanged = true;
        }

        if (bAnimChanged)
        {
            m_pPlayer->Set_AnimationIndex(animIndex);
        }

        ImGui::Text("Current Anim Name: %s",
            animIndex < m_pPlayer->Get_Model()->Get_Animations().size()
            ? m_pPlayer->Get_Model()->Get_CurAnimation()->Get_Name().c_str()
            : "None");

        if (ImGui::IsKeyPressed(ImGuiKey_Slash))
        {
            m_pPlayer->Set_AnimationIndex(animIndex);
        }

        ImGui::Separator();
        ImGui::Checkbox("Stop Animation", m_pPlayer->Get_StopAnimationPtr());
        if (ImGui::IsKeyPressed(ImGuiKey_Pause))
            m_pPlayer->Set_StopAnimation();

        ImGui::Separator();
        ImGui::Text("Model Duration: %.2f sec", m_pPlayer->Get_ModelDuration() * 0.05f);
        ImGui::Text("Current Track: %.2f", m_pPlayer->Get_ModelCurrentTrack() * 0.05f);

    }

    ImGui::End();
}
#endif

void CEffect_Tool::ShowPointPresetManager()
{
    ImGui::Begin("Presets");

    HandlePointPresetSavePopup();
    ShowPointPresetJsonList();
    ShowPointPresetMemoryList();

    ImGui::End();
}

void CEffect_Tool::HandlePointPresetSavePopup()
{
    static char szPresetName[64] = "";
    static bool bSetFocus = false;
    static int selectedIdx = -1; // 기존 프리셋 덮어쓰기 선택용

    if (ImGui::Button("Save New Preset") || (m_pGameInstance->Key_Pressing(DIK_LCONTROL) && m_pGameInstance->Key_Down(DIK_S)))
    {
        ImGui::OpenPopup("SavePointPresetPopup");
        bSetFocus = true;
        selectedIdx = -1;
    }

    if (ImGui::BeginPopup("SavePointPresetPopup"))
    {
        ImGui::Text("Enter preset name:");
        if (bSetFocus)
        {
            ImGui::SetKeyboardFocusHere();
            bSetFocus = false;
        }

        bool bConfirmed = ImGui::InputText("Preset Name", szPresetName, IM_ARRAYSIZE(szPresetName), ImGuiInputTextFlags_EnterReturnsTrue);

        // 기존 프리셋 선택 → 이름 자동 채우기
        if (ImGui::BeginCombo("Overwrite Existing", selectedIdx >= 0 ? To_String(m_Presets.PointPresets[selectedIdx].GameObjectname).c_str() : "None"))
        {
            for (int i = 0; i < (int)m_Presets.PointPresets.size(); ++i)
            {
                bool isSelected = (i == selectedIdx);
                std::string displayName = To_String(m_Presets.PointPresets[i].GameObjectname);
                if (ImGui::Selectable(displayName.c_str(), isSelected))
                {
                    selectedIdx = i;
                    strncpy_s(szPresetName, displayName.c_str(), IM_ARRAYSIZE(szPresetName));
                }
                if (isSelected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        if (bConfirmed || ImGui::Button("Confirm Save"))
        {
            if (szPresetName[0] != '\0')
            {
                _wstring szName = To_WString(szPresetName);
                if (selectedIdx >= 0)
                {
                    m_Presets.PointPresets[selectedIdx].GameObjectname = szName;
                    m_Presets.PointPresets[selectedIdx].TextureComponentName = m_pPointParticlePreview->Get_TexturePrototypeTag();
                    m_Presets.PointPresets[selectedIdx].ShaderComponentName = TEXT("Prototype_Component_Shader_PointParticle");
                    m_Presets.PointPresets[selectedIdx].ParticleComponentName = TEXT("Prototype_Component_PointParticle");
                    m_Presets.PointPresets[selectedIdx].desc = m_PointDesc;
                    m_Presets.PointPresets[selectedIdx].isLoop = m_pPointParticlePreview->IsLoop();
                    m_Presets.PointPresets[selectedIdx].ePass = m_pPointParticlePreview->Get_ShaderPass();
                    m_Presets.PointPresets[selectedIdx].bloomColor = m_pPointParticlePreview->Get_BloomColor();
                    m_Presets.PointPresets[selectedIdx].bloomStrength = m_pPointParticlePreview->Get_BloomStrength();
                    m_Presets.PointPresets[selectedIdx].emissiveStrength = m_pPointParticlePreview->Get_EmissiveStrength();
                    m_Presets.PointPresets[selectedIdx].eRenderGroup = m_pPointParticlePreview->Get_RenderGroup();
                    m_Presets.PointPresets[selectedIdx].bUseOrthoProjection = m_pPointParticlePreview->Get_UseOrthoProjection();
                    m_Presets.PointPresets[selectedIdx].bUseLifeTime = m_pPointParticlePreview->Get_UseLifeTime();
                    m_Presets.PointPresets[selectedIdx].fLifeTime = m_pPointParticlePreview->Get_LifeTime();


                    SaveJsonPreset("PointPreset_" + std::string(szPresetName) + ".json", m_Presets.PointPresets[selectedIdx]);
                    m_pGameInstance->Add_DebugMessage("Overwrote: " + std::string(szPresetName));
                }
                else
                {
                    // 새 프리셋 추가
                    m_Presets.PointPresets.push_back(NamedPointPreset());
                    m_Presets.PointPresets.back().GameObjectname = szName;
                    m_Presets.PointPresets.back().TextureComponentName = m_pPointParticlePreview->Get_TexturePrototypeTag();
                    m_Presets.PointPresets.back().ShaderComponentName = TEXT("Prototype_Component_Shader_PointParticle");
                    m_Presets.PointPresets.back().ParticleComponentName = TEXT("Prototype_Component_PointParticle");
                    m_Presets.PointPresets.back().desc = m_PointDesc;
                    m_Presets.PointPresets.back().isLoop = m_pPointParticlePreview->IsLoop();
                    m_Presets.PointPresets.back().ePass = m_pPointParticlePreview->Get_ShaderPass();
                    m_Presets.PointPresets.back().bloomColor = m_pPointParticlePreview->Get_BloomColor();
                    m_Presets.PointPresets.back().bloomStrength = m_pPointParticlePreview->Get_BloomStrength();
                    m_Presets.PointPresets.back().emissiveStrength = m_pPointParticlePreview->Get_EmissiveStrength();
                    m_Presets.PointPresets.back().eRenderGroup = m_pPointParticlePreview->Get_RenderGroup();
                    m_Presets.PointPresets.back().bUseOrthoProjection = m_pPointParticlePreview->Get_UseOrthoProjection();
                    m_Presets.PointPresets.back().bUseLifeTime = m_pPointParticlePreview->Get_UseLifeTime();
                    m_Presets.PointPresets.back().fLifeTime = m_pPointParticlePreview->Get_LifeTime();

                    SaveJsonPreset("PointPreset_" + std::string(szPresetName) + ".json", m_Presets.PointPresets.back());
                    m_pGameInstance->Add_DebugMessage("Saved: " + std::string(szPresetName));
                }

                szPresetName[0] = '\0';
                selectedIdx = -1;
                ImGui::CloseCurrentPopup();
            }
        }

        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
        {
            szPresetName[0] = '\0';
            selectedIdx = -1;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void CEffect_Tool::ShowPointPresetJsonList()
{
    ImGui::Separator();
    ImGui::Text("Available PointPreset JSONs in Folder");

    static int selectedJsonIdx = -1;
    static std::vector<std::string> pointPresetFiles;

    static char searchBuffer[128] = "";
    ImGui::InputText("Search", searchBuffer, IM_ARRAYSIZE(searchBuffer));

    // 매번 갱신하지 않고 정적 리스트로 유지 가능
    pointPresetFiles.clear();
    for (const auto& entry : std::filesystem::directory_iterator("../Bin/DataFiles/EffectPresets/"))
    {
        if (entry.path().extension() == ".json" &&
            entry.path().filename().string().find("PointPreset_") != std::string::npos)
        {
            std::string filename = entry.path().filename().string();

            if (filename.find("PointPreset_") != std::string::npos &&
                std::string(searchBuffer).empty() == false &&
                filename.find(searchBuffer) == std::string::npos)
                continue;

            pointPresetFiles.push_back(filename);
        }
    }

    static int pendingDeleteIndex = -1;
    static std::string pendingDeleteFullPath;
    if (ImGui::BeginListBox("##PointPresetFiles", ImVec2(400, 150)))
    {
        for (int i = 0; i < pointPresetFiles.size(); ++i)
        {
            ImGui::PushID(i);

            bool isSelected = (i == selectedJsonIdx);
            if (ImGui::Selectable(pointPresetFiles[i].c_str(), isSelected, ImGuiSelectableFlags_None, ImVec2(300, 0)))
            {
                selectedJsonIdx = i;

                selectedJsonIdx = i;

                // Load preset
                PresetStorage loaded;
                std::string fileOnly = pointPresetFiles[i];
                fileOnly = fileOnly.substr(0, fileOnly.find(".json"));
                LoadJsonPreset(fileOnly, loaded);

                if (!loaded.PointPresets.empty())
                {
                    auto& preset = loaded.PointPresets.front();

                    // 프리뷰에 적용
                    m_PointDesc = preset.desc;
                    m_bLoop = preset.isLoop;
                    m_pPointParticlePreview->Set_BloomColor(preset.bloomColor);
                    m_pPointParticlePreview->Set_BloomStrength(preset.bloomStrength);
                    m_pPointParticlePreview->Set_EmissiveStrength(preset.emissiveStrength);
                    m_pPointParticlePreview->Set_ShaderPass(preset.ePass);
                    m_pPointParticlePreview->Set_RenderGroup(preset.eRenderGroup);
                    m_pPointParticlePreview->Set_UseOrthoProjection(preset.bUseOrthoProjection);
                    m_pPointParticlePreview->Replace_TextureComponent(preset.TextureComponentName);
                    m_pPointParticlePreview->Set_UseLifeTime(preset.bUseLifeTime);
                    m_pPointParticlePreview->Set_LifeTime(preset.fLifeTime);
                    m_pPointParticlePreview->Spawn_Particle(m_PointDesc, m_bLoop);
                    // In-Memory 리스트에 추가 (중복 방지)
                    bool exists = std::any_of(m_Presets.PointPresets.begin(), m_Presets.PointPresets.end(),
                        [&](const NamedPointPreset& p) {
                            return p.GameObjectname == preset.GameObjectname;
                        });

                    if (!exists)
                    {
                        m_Presets.PointPresets.push_back(preset);
                        m_pGameInstance->Add_DebugMessage("Preset added to memory: " + To_String(preset.GameObjectname));
                    }
                }
            }

            ImGui::SameLine();
            if (ImGui::SmallButton("Delete"))
            {
                pendingDeleteIndex = i;
                pendingDeleteFullPath = "../Bin/DataFiles/EffectPresets/" + pointPresetFiles[i];
                ImGui::OpenPopup("ConfirmFileDeletePopup");
            }
            if (ImGui::BeginPopup("ConfirmFileDeletePopup"))
            {
                if (pendingDeleteIndex >= 0 && pendingDeleteIndex < pointPresetFiles.size())
                {
                    const std::string& file = pointPresetFiles[pendingDeleteIndex];

                    ImGui::Text("Are you sure you want to delete:");
                    ImGui::TextColored(ImVec4(1.f, 0.5f, 0.5f, 1.f), "%s", file.c_str());

                    if (ImGui::Button("Yes") || m_pGameInstance->Key_Down(DIK_RETURN))
                    {
                        if (std::filesystem::exists(pendingDeleteFullPath))
                        {
                            if (!MoveToRecycleBin(pendingDeleteFullPath))
                                m_pGameInstance->Add_DebugMessage("Failed to move to Recycle Bin : File in use or insufficient permission");
                            else
                                m_pGameInstance->Add_DebugMessage("Moved to Recycle Bin : " + file);
                        }

                        pendingDeleteIndex = -1;
                        selectedJsonIdx = -1;
                        pendingDeleteFullPath.clear();
                        ImGui::CloseCurrentPopup();
                    }

                    ImGui::SameLine();

                    if (ImGui::Button("Cancel") || m_pGameInstance->Key_Down(DIK_BACKSPACE))
                    {
                        pendingDeleteIndex = -1;
                        pendingDeleteFullPath.clear();
                        ImGui::CloseCurrentPopup();
                    }
                }

                ImGui::EndPopup();
            }
            ImGui::PopID();
        }
        ImGui::EndListBox();
    }
}

void CEffect_Tool::ShowPointPresetMemoryList()
{
    // === 인메모리 Preset 목록 ===
    ImGui::Spacing(); ImGui::Separator();
    ImGui::Text("In-Memory Presets");
    auto& list = m_Presets.PointPresets;
    static int pendingRemoveIndex = -1; // 삭제 대기 인덱스

    for (int i = 0; i < list.size(); ++i)
    {
        ImGui::PushID(i);
        ImGui::BulletText("%s", To_String(list[i].GameObjectname).c_str());

        ImGui::SameLine(200);
        if (ImGui::Button("Load")) {
            m_PointDesc = list[i].desc;
            m_bLoop = list[i].isLoop;
            m_pPointParticlePreview->Set_BloomColor(list[i].bloomColor);
            m_pPointParticlePreview->Set_BloomStrength(list[i].bloomStrength);
            m_pPointParticlePreview->Set_EmissiveStrength(list[i].emissiveStrength);
            m_pPointParticlePreview->Set_ShaderPass(list[i].ePass);
            m_pPointParticlePreview->Set_RenderGroup(list[i].eRenderGroup);
            m_pPointParticlePreview->Set_UseOrthoProjection(list[i].bUseOrthoProjection);
            m_pPointParticlePreview->Replace_TextureComponent(list[i].TextureComponentName);
            m_pPointParticlePreview->Spawn_Particle(m_PointDesc, m_bLoop);
        }

        ImGui::SameLine();
        if (ImGui::Button("SaveJson")) {
            std::string fileName = "PointPreset_" + To_String(list[i].GameObjectname) + ".json";
            SaveJsonPreset(fileName, list[i]);
        }

        ImGui::SameLine();
        if (ImGui::Button("X"))
        {
            pendingRemoveIndex = i;
            ImGui::OpenPopup("ConfirmRemovePreset");
        }
        if (ImGui::BeginPopup("ConfirmRemovePreset"))
        {
            if (pendingRemoveIndex >= 0 && pendingRemoveIndex < list.size())
            {
                std::string name = To_String(list[pendingRemoveIndex].GameObjectname);
                ImGui::Text("Are you sure you want to delete '%s'?", name.c_str());

                if (ImGui::Button("Yes") || m_pGameInstance->Key_Down(DIK_RETURN))
                {
                    list.erase(list.begin() + pendingRemoveIndex);
                    pendingRemoveIndex = -1;
                    ImGui::CloseCurrentPopup();
                }

                ImGui::SameLine();
                if (ImGui::Button("Cancel") || m_pGameInstance->Key_Down(DIK_BACKSPACE))
                {
                    pendingRemoveIndex = -1;
                    ImGui::CloseCurrentPopup();
                }
            }

            ImGui::EndPopup();
        }

        ImGui::PopID();
    }
}

void CEffect_Tool::ShowQuadPresetManager()
{
    ImGui::Begin("Presets");

    static char szPresetName[64] = "";
    static bool bSetFocus = false;
    static int selectedIdx = -1; // 기존 프리셋 덮어쓰기 선택용

    if (ImGui::Button("Save New Preset") || (m_pGameInstance->Key_Pressing(DIK_LCONTROL) && m_pGameInstance->Key_Down(DIK_S)))
    {
        ImGui::OpenPopup("SaveQuadPresetPopup");
        bSetFocus = true;
        selectedIdx = -1;
    }

    if (ImGui::BeginPopup("SaveQuadPresetPopup"))
    {
        ImGui::Text("Enter preset name:");
        if (bSetFocus)
        {
            ImGui::SetKeyboardFocusHere();
            bSetFocus = false;
        }

        bool bConfirmed = ImGui::InputText("Preset Name", szPresetName, IM_ARRAYSIZE(szPresetName), ImGuiInputTextFlags_EnterReturnsTrue);

        // 기존 프리셋 선택 → 이름 자동 채우기
        if (ImGui::BeginCombo("Overwrite Existing", selectedIdx >= 0 ? To_String(m_Presets.QuadPresets[selectedIdx].GameObjectname).c_str() : "None"))
        {
            for (int i = 0; i < (int)m_Presets.QuadPresets.size(); ++i)
            {
                bool isSelected = (i == selectedIdx);
                std::string displayName = To_String(m_Presets.QuadPresets[i].GameObjectname);
                if (ImGui::Selectable(displayName.c_str(), isSelected))
                {
                    selectedIdx = i;
                    strncpy_s(szPresetName, displayName.c_str(), IM_ARRAYSIZE(szPresetName));
                }
                if (isSelected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        if (bConfirmed || ImGui::Button("Confirm Save"))
        {
            if (szPresetName[0] != '\0')
            {
                _wstring szName = To_WString(szPresetName);

                if (selectedIdx >= 0)
                {
                    // 덮어쓰기
                    auto& preset = m_Presets.QuadPresets[selectedIdx];
                    preset.GameObjectname = szName;
                    preset.TextureComponentName = m_pQuadParticlePreview->Get_TexturePrototypeTag();
                    preset.ShaderComponentName = TEXT("Prototype_Component_Shader_QuadParticle");
                    preset.ParticleComponentName = TEXT("Prototype_Component_QuadParticle");
                    preset.desc = m_QuadDesc;
                    preset.spriteUV = m_pQuadParticlePreview->Get_SpriteUV();
                    preset.isLoop = m_pQuadParticlePreview->IsLoop();
                    preset.ePass = m_pQuadParticlePreview->Get_ShaderPass();
                    preset.bloomColor = m_pQuadParticlePreview->Get_BloomColor();
                    preset.bloomStrength = m_pQuadParticlePreview->Get_BloomStrength();
                    preset.emissiveStrength = m_pQuadParticlePreview->Get_EmissiveStrength();
                    preset.bUseLifeTime = m_pQuadParticlePreview->Get_UseLifeTime();
                    preset.fLifeTime = m_pQuadParticlePreview->Get_LifeTime();


                    SaveJsonPreset_Quad("QuadPreset_" + std::string(szPresetName) + ".json", preset);
                    m_pGameInstance->Add_DebugMessage("Overwrote: " + std::string(szPresetName));
                }
                else
                {
                    // 새로 추가
                    NamedQuadPreset preset;
                    preset.GameObjectname = szName;
                    preset.TextureComponentName = m_pQuadParticlePreview->Get_TexturePrototypeTag();
                    preset.ShaderComponentName = TEXT("Prototype_Component_Shader_QuadParticle");
                    preset.ParticleComponentName = TEXT("Prototype_Component_QuadParticle");
                    preset.desc = m_QuadDesc;
                    preset.spriteUV = m_pQuadParticlePreview->Get_SpriteUV();
                    preset.isLoop = m_pQuadParticlePreview->IsLoop();
                    preset.ePass = m_pQuadParticlePreview->Get_ShaderPass();
                    preset.bloomColor = m_pQuadParticlePreview->Get_BloomColor();
                    preset.bloomStrength = m_pQuadParticlePreview->Get_BloomStrength();
                    preset.emissiveStrength = m_pQuadParticlePreview->Get_EmissiveStrength();
                    preset.bUseLifeTime = m_pQuadParticlePreview->Get_UseLifeTime();
                    preset.fLifeTime = m_pQuadParticlePreview->Get_LifeTime();

                    m_Presets.QuadPresets.push_back(preset);
                    SaveJsonPreset_Quad("QuadPreset_" + std::string(szPresetName) + ".json", m_Presets.QuadPresets.back());
                    m_pGameInstance->Add_DebugMessage("Saved: " + std::string(szPresetName));
                }

                szPresetName[0] = '\0';
                selectedIdx = -1;
                ImGui::CloseCurrentPopup();
            }
        }

        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
        {
            szPresetName[0] = '\0';
            selectedIdx = -1;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    ImGui::Separator();
    ImGui::Text("Available QuadPreset JSONs in Folder");

    static int selectedJsonIdx = -1;
    static std::vector<std::string> quadPresetFiles;

    static int pendingDeleteIndex = -1;
    static std::string pendingDeleteFullPath;

    static char quadSearchBuffer[128] = "";
    ImGui::InputText("Search", quadSearchBuffer, IM_ARRAYSIZE(quadSearchBuffer));

    quadPresetFiles.clear();
    for (const auto& entry : std::filesystem::directory_iterator("../Bin/DataFiles/EffectPresets/"))
    {
        if (entry.path().extension() == ".json")
        {
            std::string filename = entry.path().filename().string();
            if (filename.find("QuadPreset_") != std::string::npos &&
                (std::strlen(quadSearchBuffer) == 0 || filename.find(quadSearchBuffer) != std::string::npos))
            {
                quadPresetFiles.push_back(filename);
            }
        }
    }

    if (ImGui::BeginListBox("##QuadPresetFiles", ImVec2(400, 150)))
    {
        for (int i = 0; i < quadPresetFiles.size(); ++i)
        {
            ImGui::PushID(i);
            bool isSelected = (i == selectedJsonIdx);
            if (ImGui::Selectable(quadPresetFiles[i].c_str(), isSelected, ImGuiSelectableFlags_None, ImVec2(300, 0)))
            {
                selectedJsonIdx = i;

                // Load JSON preset when selected
                PresetStorage loaded;
                std::string fileOnly = quadPresetFiles[i];
                fileOnly = fileOnly.substr(0, fileOnly.find(".json"));
                LoadJsonPreset_Quad(fileOnly, loaded);

                if (!loaded.QuadPresets.empty())
                {
                    auto& preset = loaded.QuadPresets.front();
                    m_QuadDesc = preset.desc;
                    m_bLoop = preset.isLoop;
                    m_pQuadParticlePreview->Set_BloomColor(preset.bloomColor);
                    m_pQuadParticlePreview->Set_BloomStrength(preset.bloomStrength);
                    m_pQuadParticlePreview->Set_EmissiveStrength(preset.emissiveStrength);
                    m_pQuadParticlePreview->Set_ShaderPass(preset.ePass);
                    m_pQuadParticlePreview->Replace_TextureComponent(preset.TextureComponentName);
                    m_pQuadParticlePreview->Set_UseLifeTime(preset.bUseLifeTime);
                    m_pQuadParticlePreview->Set_LifeTime(preset.fLifeTime);

                    // 리스트에 없으면 추가
                    bool exists = std::any_of(
                        m_Presets.QuadPresets.begin(), m_Presets.QuadPresets.end(),
                        [&](const NamedQuadPreset& p) {
                            return p.GameObjectname == preset.GameObjectname;
                        });

                    if (!exists)
                    {
                        m_Presets.QuadPresets.push_back(preset);
                        m_pGameInstance->Add_DebugMessage("Preset added to memory: " + To_String(preset.GameObjectname));
                    }
                }
            }

            ImGui::SameLine();
            if (ImGui::SmallButton("Delete")) {
                pendingDeleteIndex = i;
                pendingDeleteFullPath = "../Bin/DataFiles/EffectPresets/" + quadPresetFiles[i];
                ImGui::OpenPopup("ConfirmQuadFileDeletePopup");
            }

            if (ImGui::BeginPopup("ConfirmQuadFileDeletePopup"))
            {
                if (pendingDeleteIndex >= 0 && pendingDeleteIndex < quadPresetFiles.size())
                {
                    const std::string& file = quadPresetFiles[pendingDeleteIndex];
                    ImGui::Text("Are you sure you want to delete:");
                    ImGui::TextColored(ImVec4(1.f, 0.5f, 0.5f, 1.f), "%s", file.c_str());

                    if (ImGui::Button("Yes") || m_pGameInstance->Key_Down(DIK_RETURN)) {
                        if (std::filesystem::exists(pendingDeleteFullPath))
                        {
                            if (!MoveToRecycleBin(pendingDeleteFullPath))
                                m_pGameInstance->Add_DebugMessage("Failed to move to Recycle Bin : File in use or insufficient permission");
                            else
                                m_pGameInstance->Add_DebugMessage("Moved to Recycle Bin : " + file);
                        }
                        pendingDeleteIndex = -1;
                        selectedJsonIdx = -1;
                        pendingDeleteFullPath.clear();
                        ImGui::CloseCurrentPopup();
                    }

                    ImGui::SameLine();
                    if (ImGui::Button("Cancel") || m_pGameInstance->Key_Down(DIK_BACKSPACE)) {
                        pendingDeleteIndex = -1;
                        pendingDeleteFullPath.clear();
                        ImGui::CloseCurrentPopup();
                    }
                }
                ImGui::EndPopup();
            }
            ImGui::PopID();
        }
        ImGui::EndListBox();
    }

    ImGui::Separator();
    ImGui::Text("In-Memory Quad Presets");
    auto& list = m_Presets.QuadPresets;
    static int pendingRemoveIndex = -1;

    for (int i = 0; i < list.size(); ++i)
    {
        ImGui::PushID(i);
        ImGui::BulletText("%s", To_String(list[i].GameObjectname).c_str());

        ImGui::SameLine(200);
        if (ImGui::Button("Load")) {
            m_QuadDesc = list[i].desc;
            m_bLoop = list[i].isLoop;
            m_pQuadParticlePreview->Set_BloomColor(list[i].bloomColor);
            m_pQuadParticlePreview->Set_BloomStrength(list[i].bloomStrength);
            m_pQuadParticlePreview->Set_EmissiveStrength(list[i].emissiveStrength);
            m_pQuadParticlePreview->Set_ShaderPass(list[i].ePass);
            m_pQuadParticlePreview->Replace_TextureComponent(list[i].TextureComponentName);
            m_pQuadParticlePreview->Set_UseLifeTime(list[i].bUseLifeTime);
            m_pQuadParticlePreview->Set_LifeTime(list[i].fLifeTime);
            m_pQuadParticlePreview->Spawn_Particle(m_QuadDesc, m_bLoop);

            m_pGameInstance->Add_DebugMessage("Loaded QuadPreset: " + To_String(list[i].GameObjectname));
        }

        ImGui::SameLine();
        if (ImGui::Button("SaveJson")) {
            std::string fileName = "QuadPreset_" + To_String(list[i].GameObjectname) + ".json";
            SaveJsonPreset_Quad(fileName, list[i]);
        }

        ImGui::SameLine();
        if (ImGui::Button("X")) {
            pendingRemoveIndex = i;
            ImGui::OpenPopup("ConfirmRemoveQuadPreset");
        }

        if (ImGui::BeginPopup("ConfirmRemoveQuadPreset"))
        {
            if (pendingRemoveIndex >= 0 && pendingRemoveIndex < list.size())
            {
                std::string name = To_String(list[pendingRemoveIndex].GameObjectname);
                ImGui::Text("Are you sure you want to delete '%s'?", name.c_str());

                if (ImGui::Button("Yes") || m_pGameInstance->Key_Down(DIK_RETURN)) {
                    list.erase(list.begin() + pendingRemoveIndex);
                    pendingRemoveIndex = -1;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel") || m_pGameInstance->Key_Down(DIK_BACKSPACE)) {
                    pendingRemoveIndex = -1;
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::EndPopup();
        }
        ImGui::PopID();
    }

    ImGui::End();
}

void CEffect_Tool::ShowTrailPresetManager()
{
}

void CEffect_Tool::PointParticleFocusOnOff()
{
    ImGui::Begin("Camera Debug", nullptr, ImGuiWindowFlags_NoFocusOnAppearing);

    if (m_pCamera)
    {
        ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark), "Camera Focus Settings");
        ImGui::Separator();

        bool bTemp = m_pCamera->Get_ActiveFollow();

        if (ImGui::Checkbox("Follow Target", &bTemp))
        {
            m_pCamera->Set_ActiveFollow(bTemp);
            m_pGameInstance->Add_DebugMessage(bTemp ? "Camera Following: ON" : "Camera Following: OFF");
        }

        static int iIndex = 0;
        ImGui::DragInt("Focus Index", &iIndex, 1, 0, m_pPointParticlePreview->Get_InstanceCount());

        ImGui::Spacing();

        if (ImGui::Button("Apply Focus Index"))
        {
            m_pCamera->Set_FocusIndex(iIndex);
            m_pGameInstance->Add_DebugMessage("Changed Focus Index to: " + std::to_string(iIndex));
        }


        ImGui::Spacing();
        ImGui::Text("Current Focus Index: %d", m_pCamera->Get_FocusIndex());
        ImGui::Text("Following: %s", m_pCamera->Is_Following() ? "True" : "False");
    }

    ImGui::End();
}

void CEffect_Tool::SaveJsonPreset(const std::string& fileName, NamedPointPreset preset)
{
    CEffectPresetSerializer::SaveJsonPreset(fileName, preset, m_pPointParticlePreview);
}

void CEffect_Tool::SaveJsonPreset_Quad(const std::string& fileName, NamedQuadPreset preset)
{
    CEffectPresetSerializer::SaveJsonPreset_Quad(fileName, preset, m_pQuadParticlePreview);
}

void CEffect_Tool::LoadJsonPreset(const std::string& fileNameOnly, PresetStorage& outPresets)
{
    CEffectPresetSerializer::LoadJsonPreset(fileNameOnly, outPresets, m_pPointParticlePreview);
}

void CEffect_Tool::LoadJsonPreset_Quad(const std::string& fileNameOnly, PresetStorage& outPresets)
{
    CEffectPresetSerializer::LoadJsonPreset_Quad(fileNameOnly, outPresets, m_pQuadParticlePreview);
}

void CEffect_Tool::SaveJsonPreset_MeshEffect(const std::string& fileNameOnly, PresetStorage& outPresets)
{
    CEffectPresetSerializer::SaveJsonPreset_MeshEffect(fileNameOnly, outPresets, m_pMeshEffectPreview);
}

void CEffect_Tool::LoadJsonPreset_MeshEffect(const std::string& fileNameOnly, PresetStorage& outPresets)
{
    CEffectPresetSerializer::LoadJsonPreset_MeshEffect(fileNameOnly, outPresets, m_pMeshEffectPreview);
}

void CEffect_Tool::Ready_GameObject()
{
    // 1. 파티클 프리뷰 생성
    m_pPointParticlePreview = static_pointer_cast<CPointParticle_Preview>(
        m_pGameInstance->Add_GameObject(LEVEL_EFFECT_TOOL, TEXT("Prototype_GameObject_PointParticle_Preview"),
            LEVEL_EFFECT_TOOL, L"Effect_Tool"));

    m_pQuadParticlePreview = static_pointer_cast<CQuadParticle_Preview>(
        m_pGameInstance->Add_GameObject(LEVEL_EFFECT_TOOL, TEXT("Prototype_GameObject_QuadParticle_Preview"),
            LEVEL_EFFECT_TOOL, L"Effect_Tool"));

    m_pTrailParticlePreview = static_pointer_cast<CTrailParticle_Preview>(
        m_pGameInstance->Add_GameObject(LEVEL_EFFECT_TOOL, TEXT("Prototype_GameObject_TrailParticle_Preview"),
            LEVEL_EFFECT_TOOL, L"Effect_Tool"));

    m_pMeshEffectPreview = static_pointer_cast<CMeshEffect_Preview>(
        m_pGameInstance->Add_GameObject(LEVEL_EFFECT_TOOL, TEXT("Prototype_GameObject_MeshEffect_Preview"),
            LEVEL_EFFECT_TOOL, L"Effect_Tool"));

    // 2. 카메라 생성
    CCamera_EffectTool::CAMERA_FREE_DESC Desc{};
    Desc.pGameObjectTag = TEXT("GameObject_Camera_EffectTool");
    Desc.vEye = _float3(0.f, 3.f, -15.f);
    Desc.vAt = _float3(0.f, 1.5f, 0.f);
    Desc.fFov = XMConvertToRadians(60.f);
    Desc.fNear = 0.01f;
    Desc.fFar = 500.f;
    Desc.fMouseSensor = 0.07f;
    Desc.fSpeedPerSec = 10.f;
    Desc.fRotationPerSec = XMConvertToRadians(180.f);

    m_pCamera = static_pointer_cast<CCamera_EffectTool>(
        m_pGameInstance->Add_GameObject(LEVEL_EFFECT_TOOL, TEXT("Prototype_GameObject_Camera_EffectTool"),
            LEVEL_EFFECT_TOOL, L"Effect_Tool", &Desc));

    m_pGameInstance->Add_Camera("Effect_Tool_Camera", m_pCamera);
    m_pGameInstance->Active_Camera("Effect_Tool_Camera");

#ifndef EFFECT_TOOL
    m_pPlayer = static_pointer_cast<CPlayer_For_EffectTool>(m_pGameInstance->Add_GameObject(LEVEL_EFFECT_TOOL, TEXT("Prototype_GameObject_Player_For_EffectTool"),
        LEVEL_EFFECT_TOOL, L"Effect_Tool"));
#endif

    // 3. 디버그 로그
    if (nullptr != m_pPointParticlePreview && nullptr != m_pQuadParticlePreview)
        m_pGameInstance->Add_DebugMessage("Effect Tool Initialized Successfully");
    else
        m_pGameInstance->Add_DebugMessage("Effect Tool Initialized Fail");

    // 4. 타겟 등록
    if (m_pCamera && m_pPointParticlePreview)
    {
        m_pCamera->Add_Target(m_pPointParticlePreview);
    }

    m_pPointParticlePreview->Set_ToolMode(true);
    m_pQuadParticlePreview->Set_ToolMode(true);
    m_pTrailParticlePreview->Set_ToolMode(true);
    m_pMeshEffectPreview->Set_ToolMode(true);
}

HRESULT CEffect_Tool::Ready_All_EffectMesh()
{
#pragma region Effect Mesh
    std::wstring meshFolderPath = L"../Bin/Resources/Models/EffectMesh/";
    std::wstring meshSearchPattern = meshFolderPath + L"*.bin";

    WIN32_FIND_DATA meshFindData;
    HANDLE hMeshFind = FindFirstFile(meshSearchPattern.c_str(), &meshFindData);

    _matrix PreTransformMatrix = XMMatrixRotationY(XMConvertToRadians(90.f));

    if (hMeshFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(meshFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                std::wstring fileName = meshFindData.cFileName; // e.g., BardTripleStroke_nonAnim.bin
                std::wstring tagName = fileName.substr(0, fileName.find_last_of(L'.')); // BardTripleStroke_nonAnim
                std::wstring prototypeTag = L"Prototype_Component_EffectModel_" + tagName;
                std::string fullPath = To_String(meshFolderPath + fileName);

                if (m_pGameInstance->Is_Prototype_Registered(prototypeTag, LEVEL_STATIC))
                    continue;

                if (FAILED(m_pGameInstance->Add_Prototype(LEVEL_STATIC, prototypeTag.c_str(),
                    CModel::Create(CImGui_Manager::GetInstance()->Get_Device(), CImGui_Manager::GetInstance()->Get_Context(), MODEL_TYPE::MODEL_NONANIM, fullPath.c_str(), PreTransformMatrix))))
                {
                    m_pGameInstance->Add_DebugMessage("Failed to register effect mesh: " + To_String(prototypeTag));
                }
            }
        } while (FindNextFile(hMeshFind, &meshFindData));
        FindClose(hMeshFind);
    }
    else
    {
        m_pGameInstance->Add_DebugMessage("Effect mesh folder not found: " + To_String(meshFolderPath));
    }
#pragma endregion

    return S_OK;
}

void CEffect_Tool::Ready_MeshEffectPrototypeNames()
{
    if(FAILED(Ready_All_EffectMesh()))
        return;

    std::wstring meshFolderPath = L"../Bin/Resources/Models/EffectMesh/";
    std::wstring meshSearchPattern = meshFolderPath + L"*.bin";

    WIN32_FIND_DATA meshFindData;
    HANDLE hMeshFind = FindFirstFile(meshSearchPattern.c_str(), &meshFindData);

    if (hMeshFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(meshFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                std::wstring fileName = meshFindData.cFileName; // 예: Beam_02_nonAnim.bin
                std::wstring tagName = fileName.substr(0, fileName.find_last_of(L'.')); // 확장자 제거
                std::wstring prototypeTag = L"Prototype_Component_EffectModel_" + tagName;

                m_vecEffectMeshTags.push_back(prototypeTag); // 그냥 이름만 저장
            }
        } while (FindNextFile(hMeshFind, &meshFindData));
        FindClose(hMeshFind);
    }
    else
    {
        m_pGameInstance->Add_DebugMessage("Effect mesh folder does not exist: " + To_String(meshFolderPath));
    }
}

void CEffect_Tool::Ready_PlayerModel()
{
    if (nullptr == (m_pGameInstance->Add_GameObject(LEVEL_STATIC, TEXT("Prototype_GameObject_Player"),
        LEVEL_GAMEPLAY, L"strLayerTag")))
        return;
}

void CEffect_Tool::AutoBuildPackage(const std::wstring& mainName, const std::wstring& folder)
{
    struct SE { std::string type; std::wstring file; int idx; };
    std::vector<SE> temp;                    // ← JSON용이 아니라 일단 스캔 결과만

    const wchar_t* prefixes[] = { L"MeshPreset", L"PointPreset", L"QuadPreset", L"TrailPreset" };

    std::wstring search = folder + L"*Preset_" + mainName + L"_*.json";

    WIN32_FIND_DATAW fd{};
    HANDLE hFind = FindFirstFileW(search.c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE)
        return;

    do
    {
        for (const wchar_t* pre : prefixes)
        {
            int idx = ExtractIndex(fd.cFileName, pre, mainName);
            if (idx >= 0)
            {
                // "MeshPreset" → "Mesh"
                std::string type = To_String(pre).substr(0, std::wcslen(pre) - 6);
                temp.push_back({ type, fd.cFileName, idx });
                break;
            }
        }
    } while (FindNextFileW(hFind, &fd));
    FindClose(hFind);

    if (temp.empty())
        return;

    std::sort(temp.begin(), temp.end(),
        [](const SE& a, const SE& b)
        {   // 타입 우선, 그다음 인덱스
            if (a.type == b.type)  return a.idx < b.idx;
            return a.type < b.type;
        });

    // ───── UI용 벡터 갱신 ─────
    m_workingPreset.clear();
    for (auto& s : temp)
    {
        WorkingSubEffect w;
        w.type = s.type;
        w.filePath = folder + s.file;    // 폴더 포함
        w.delay = 0.f;
        w.idx = s.idx;
        m_workingPreset.push_back(std::move(w));
    }

    m_pGameInstance->Add_DebugMessage("Package built: " +
        std::to_string(m_workingPreset.size()) + " sub-effects");
}

void CEffect_Tool::DiscoverAllPackages(const std::wstring& folder)
{
    m_allPackages.clear();

    const wchar_t* prefixes[] = {
        L"MeshPreset", L"PointPreset",
        L"QuadPreset", L"TrailPreset"
    };

    WIN32_FIND_DATAW fd{};
    std::wstring search = folder + L"*Preset_*.json";
    HANDLE hFind = FindFirstFileW(search.c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE) return;

    std::unordered_map<std::wstring, std::vector<WorkingSubEffect>> table;

    do {
        for (const wchar_t* pre : prefixes)
        {
            int idx = ExtractIndex(fd.cFileName, pre);
            if (idx >= 0)
            {
                std::wstring main = ExtractMainName(fd.cFileName, pre);
                std::string type = To_String(pre).substr(0, std::wcslen(pre) - 6);

                table[main].push_back({
                    type,
                    folder + fd.cFileName,
                    0.f, // delay는 잠시 후 덮어씀
                    idx
                    });
                break;
            }
        }
    } while (FindNextFileW(hFind, &fd));
    FindClose(hFind);

    for (auto& [main, vec] : table)
    {
        std::sort(vec.begin(), vec.end(),
            [](const WorkingSubEffect& a, const WorkingSubEffect& b)
            {
                return (a.type == b.type) ? a.idx < b.idx : a.type < b.type;
            });

        PackageInfo info;
        info.mainName = main;
        info.effects = vec;

        const std::wstring metaName = L"EffectPreset_" + main + L".json";
        const std::wstring metaPath = folder + L"/Package/" + metaName;
        info.jsonPath = metaPath;

        std::unordered_map<std::string, float> storedDelays;

        if (std::filesystem::exists(metaPath))
        {
            std::ifstream ifs(metaPath);
            nlohmann::json root; ifs >> root;

            if (root.contains("SubEffects"))
            {
                for (const auto& e : root["SubEffects"])
                {
                    std::string file = e["FileName"].get<std::string>();
                    float delay = e.value("Delay", 0.f);

                    std::wstring fullPath = folder + To_WString(file);
                    if (std::filesystem::exists(fullPath))
                    {
                        storedDelays[file] = delay;
                    }
                    else
                    {
                        std::wstring warn = L"Deleted missing SubEffect from: " + To_WString(file);
                        m_pGameInstance->Add_DebugMessage(To_String(warn));
                    }
                }
            }
        }

        // 실제 존재하는 파일만 유지
        std::vector<WorkingSubEffect> validEffects;
        for (auto& e : info.effects)
        {
            std::string fileOnly = std::filesystem::path(e.filePath).filename().string();
            if (storedDelays.find(fileOnly) != storedDelays.end())
            {
                e.delay = storedDelays[fileOnly];
                validEffects.push_back(e);
            }
            else if (std::filesystem::exists(e.filePath))
            {
                e.delay = 0.f;
                validEffects.push_back(e);
            }
            else
            {
                std::wstring msg = L"Removed Effect: " + e.filePath;
                m_pGameInstance->Add_DebugMessage(To_String(msg));
            }
        }
        info.effects = std::move(validEffects);

        // 파일 전부 사라진 경우 EffectPreset 자체 삭제
        if (info.effects.empty())
        {
            std::filesystem::remove(metaPath);
            continue; // 패키지 리스트에 추가하지 않음
        }

        // 항상 저장 (기존 JSON에 존재하던 무효 참조 제거 목적)
        nlohmann::json newRoot;
        for (const auto& e : info.effects)
        {
            newRoot["SubEffects"].push_back({
                { "Type", e.type },
                { "FileName", std::filesystem::path(e.filePath).filename().string() },
                { "Delay", e.delay }
                });
        }

        std::filesystem::create_directories(folder + L"/Package");
        std::ofstream ofs(metaPath, std::ios::trunc);
        ofs << std::setw(4) << newRoot;


        std::sort(m_allPackages.begin(), m_allPackages.end(),
            [](const PackageInfo& a, const PackageInfo& b)
            { return a.mainName < b.mainName; });

        m_allPackages.push_back(std::move(info));
    }
}

void CEffect_Tool::ReplayPresetPreview()
{
    if (m_selectedPackage < 0 || m_selectedPackage >= (int)m_allPackages.size())
        return;

    if (m_pPresetPreview)
    {
        m_pPresetPreview->Set_Active(false);
        m_pPresetPreview.reset();
    }

    /* 2. EFFECT_PRESET_DESC 구성 ------------------------------------------- */
    CEffectPresetObject::EFFECT_PRESET_DESC desc{};
    desc.szFilePath = (m_allPackages[m_selectedPackage].jsonPath);
    desc.pParentWorldMatrix = nullptr;              // 미리보기는 월드=I
    desc.offsetMatrix = {};

    /* 3. Clone & Active ---------------------------------------------------- */
    m_pPresetPreview = std::static_pointer_cast<CEffectPresetObject>(
        m_pGameInstance->Clone_Prototype(PROTOTYPE::PROTOTYPE_GAMEOBJECT,
            LEVEL_STATIC,
            L"Prototype_GameObject_EffectPresetObject",
            &desc));

    if (m_pPresetPreview)
    {
        m_pPresetPreview->Set_ToolMode(true); // 툴 모드 활성화
        m_pPresetPreview->Set_Active(true);            // Delay 로직이 내부에서 작동
    }
}

_bool CEffect_Tool::ApplyPresetDelay(std::vector<WorkingSubEffect> pWorkPreset)
{
    if (m_selectedPackage < 0 || m_selectedPackage >= (int)m_allPackages.size())
        return false;

    const std::wstring& metaPath = m_allPackages[m_selectedPackage].jsonPath;

    json root;
    if (!std::filesystem::exists(metaPath))
        return false;

    std::ifstream ifs(metaPath);
    if (!ifs.is_open())
        return false;

    ifs >> root;

    if (!root.contains("SubEffects") || !root["SubEffects"].is_array())
        return false;

    for (size_t i = 0; i < pWorkPreset.size(); ++i)
    {
        if (i >= root["SubEffects"].size())
            break;

        root["SubEffects"][i]["Delay"] = pWorkPreset[i].delay;
    }

    std::ofstream ofs(metaPath);
    ofs << std::setw(4) << root;

    return true;
}

bool CEffect_Tool::WritePackageJson(const std::wstring& fullPath, const std::vector<WorkingSubEffect>& vec)
{
    namespace fs = std::filesystem;
    using json = nlohmann::json;

    if (fs::exists(fullPath))            // 이미 있으면 건너뜀
        return true;

    json root;
    root["EffectName"] = fs::path(fullPath).stem().string(); // "Laser_Main"

    for (const auto& e : vec)
    {
        root["SubEffects"].push_back({
            { "Type",      e.type },
            { "FileName",  To_String(fs::path(e.filePath).filename().wstring()) },
            { "Delay",     e.delay }
            });
    }

    try
    {
        std::ofstream ofs(fullPath);
        ofs << std::setw(4) << root;
        return true;
    }
    catch (...)
    {
        return false;
    }
}

void CEffect_Tool::SelectPointParticleTexture(SpriteUV& spriteUV, bool& bChanged)
{
    ImGui::SeparatorText("Texture");
    ImGui::TextWrapped("Browse a folder in Images, then double-click a texture or drag it here.");
    ImGui::Button("Drop image here##Point", ImVec2(-1, 36));
    wstring tag;
    if (CEffectImageLibrary::Accept_TextureDrop(tag) && m_pPointParticlePreview)
    {
        m_pPointParticlePreview->Replace_TextureComponent(tag);
        spriteUV.m_iNumSRVs = m_pPointParticlePreview->Get_NumSRVs();
        spriteUV.m_iActiveSRVIndex = 0;
        bChanged = true;
    }
}


void CEffect_Tool::SelectQuadParticleTexture(SpriteUV& spriteUV, bool& bChanged)
{
    ImGui::SeparatorText("Texture");
    ImGui::TextWrapped("Browse a folder in Images, then double-click a texture or drag it here.");
    ImGui::Button("Drop image here##Quad", ImVec2(-1, 36));
    wstring tag;
    if (CEffectImageLibrary::Accept_TextureDrop(tag) && m_pQuadParticlePreview)
    {
        m_pQuadParticlePreview->Replace_TextureComponent(tag);
        spriteUV.m_iNumSRVs = m_pQuadParticlePreview->Get_NumSRVs();
        spriteUV.m_iActiveSRVIndex = 0;
        bChanged = true;
    }
}


void CEffect_Tool::ShowPointSpriteUVEditor()
{
    if (!m_pPointParticlePreview)
        return;

    auto spriteUV = m_pPointParticlePreview->Get_SpriteUV(); // 현재 값 가져오기

#ifndef EFFECT_TOOL
    ImGui::Begin("Sprite UV Editor", nullptr, ImGuiWindowFlags_NoFocusOnAppearing);
#endif

    bool bChanged = false;

    bChanged |= ImGui::Checkbox("Use Sprite Sheet", &spriteUV.m_bUseSpriteSheet);

    if (spriteUV.m_bUseSpriteSheet)
    {
        bChanged |= ImGui::InputInt("Frame X", &spriteUV.m_iSpriteFrameX);
        bChanged |= ImGui::InputInt("Frame Y", &spriteUV.m_iSpriteFrameY);
        bChanged |= ImGui::InputInt("Max X (Columns)", &spriteUV.m_iSpriteMaxX);
        bChanged |= ImGui::InputInt("Max Y (Rows)", &spriteUV.m_iSpriteMaxY);
        bChanged |= ImGui::InputFloat("Frame Interval", &spriteUV.m_fSpriteInterval);
        bChanged |= ImGui::InputFloat2("UV Offset", (float*)&spriteUV.m_vSpriteUVOffset);
        bChanged |= ImGui::InputFloat2("UV Scale", (float*)&spriteUV.m_vSpriteUVScale);
        if (ImGui::InputInt("Max Valid Frames", &spriteUV.m_iMaxValidFrameCount))
        {
            // 음수로 입력한 경우 자동 계산으로 전환
            if (spriteUV.m_iMaxValidFrameCount < 0)
            {
                spriteUV.m_iMaxValidFrameCount = spriteUV.m_iSpriteMaxX * spriteUV.m_iSpriteMaxY;
            }
            bChanged = true;
        }
    }
    else
    {
        bChanged |= ImGui::SliderInt("Active Texture Index", &spriteUV.m_iActiveSRVIndex, 0, spriteUV.m_iNumSRVs - 1);
        bChanged |= ImGui::SliderFloat("Frame Interval", &spriteUV.m_fSpriteInterval, 0.f, 5.0f, "%.2f");
        ImGui::Text("Total SRVs: %d", spriteUV.m_iNumSRVs);
    }

    SelectPointParticleTexture(spriteUV, bChanged);


#ifndef EFFECT_TOOL
    ImGui::End();
#endif

    if (bChanged)
    {
        m_pPointParticlePreview->Set_SpriteUV(spriteUV);  // 변경되었을 경우 반영
    }
}

void CEffect_Tool::ShowQuadSpriteUVEditor()
{
    if (!m_pQuadParticlePreview)
        return;

    auto spriteUV = m_pQuadParticlePreview->Get_SpriteUV(); // 현재 값 가져오기

#ifndef EFFECT_TOOL
    ImGui::Begin("Quad Sprite UV Editor", nullptr, ImGuiWindowFlags_NoFocusOnAppearing);
#endif

    bool bChanged = false;

    bChanged |= ImGui::Checkbox("Use Sprite Sheet", &spriteUV.m_bUseSpriteSheet);

    if (spriteUV.m_bUseSpriteSheet)
    {
        bChanged |= ImGui::InputInt("Frame X", &spriteUV.m_iSpriteFrameX);
        bChanged |= ImGui::InputInt("Frame Y", &spriteUV.m_iSpriteFrameY);
        bChanged |= ImGui::InputInt("Max X (Columns)", &spriteUV.m_iSpriteMaxX);
        bChanged |= ImGui::InputInt("Max Y (Rows)", &spriteUV.m_iSpriteMaxY);
        bChanged |= ImGui::InputFloat("Frame Interval", &spriteUV.m_fSpriteInterval);
        bChanged |= ImGui::InputFloat2("UV Offset", (float*)&spriteUV.m_vSpriteUVOffset);
        bChanged |= ImGui::InputFloat2("UV Scale", (float*)&spriteUV.m_vSpriteUVScale);
        if (ImGui::InputInt("Max Valid Frames", &spriteUV.m_iMaxValidFrameCount))
        {
            // 음수로 입력한 경우 자동 계산으로 전환
            if (spriteUV.m_iMaxValidFrameCount < 0)
            {
                spriteUV.m_iMaxValidFrameCount = spriteUV.m_iSpriteMaxX * spriteUV.m_iSpriteMaxY;
            }
            bChanged = true;
        }
    }
    else
    {
        bChanged |= ImGui::SliderInt("Active Texture Index", &spriteUV.m_iActiveSRVIndex, 0, spriteUV.m_iNumSRVs - 1);
        bChanged |= ImGui::SliderFloat("Frame Interval", &spriteUV.m_fSpriteInterval, 0.f, 5.0f, "%.2f");
        ImGui::Text("Total SRVs: %d", spriteUV.m_iNumSRVs);
    }

    SelectQuadParticleTexture(spriteUV, bChanged);

#ifndef EFFECT_TOOL
    ImGui::End();
#endif

    if (bChanged)
    {
        m_pQuadParticlePreview->Set_SpriteUV(spriteUV);  // 변경되었을 경우 반영
    }
}

const char* CEffect_Tool::GetName() const
{
    return m_strName.c_str();
}

#endif
