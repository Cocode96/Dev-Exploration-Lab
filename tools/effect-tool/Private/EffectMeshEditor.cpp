#include "EffectMeshEditor.h"
#include "GameInstance.h"
#include "Json_Manager.h"
#include "Effect_Tool_Helper.h"

#if defined(_DEBUG) || defined(EFFECT_TOOL)
void CEffectMeshEditor::Initialize(const shared_ptr<CMeshEffect_Preview>& pPreview, const vector<wstring>& modelTags, CEffectImageLibrary& images)
{
    m_pMeshEffectPreview = pPreview;
    m_vecEffectMeshTags = modelTags;
    m_pImages = &images;
    UpdateDisplayTags();
}

void CEffectMeshEditor::Render()
{
    if (!m_pMeshEffectPreview)
        return;
    ShowMeshEffectPanel();
    ShowMeshPresetManager();
}

void CEffectMeshEditor::ShowMeshEffectPanel()
{
    // MeshParticle
    if (ImGui::CollapsingHeader("Mesh effect", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::TextDisabled("Mesh Effect Controls");

        // 상단에 static 변수 추가
        static bool bLoopMeshEffect = false;
        static float fLoopTimer = 0.f;
        static float fLoopInterval = 1.0f;  // 재생 간격 (초)


        // 체크박스 UI
        bool bChanged = false;

        bChanged |= ImGui::Checkbox("Loop Playback", &bLoopMeshEffect);

        if(bLoopMeshEffect == true && bChanged)
            m_pMeshEffectPreview->Set_Loop(true);
        else if(bLoopMeshEffect == false && bChanged)
            m_pMeshEffectPreview->Set_Loop(false);

        ImGui::SameLine();

        if (ImGui::Button("Respawn Mesh Effect")
#ifndef EFFECT_TOOL
            || (!ImGui::GetIO().WantTextInput && CGameInstance::GetInstance()->Key_Down(DIK_SPACE))
#endif
        )
        {
            m_pMeshEffectPreview->Respawn();
            CGameInstance::GetInstance()->Add_DebugMessage("MeshEffect Reset");
        }

        ShowMeshEffectEditor();
    }
}

void CEffectMeshEditor::ShowMeshEffectEditor()
{
    if (!m_pMeshEffectPreview) return;

    if (ImGui::BeginTabBar("MeshEffectTabs"))
    {
        if (ImGui::BeginTabItem("Model Selector"))
        {
            ShowMeshModelSelector();

            ImGui::TextDisabled("Render Pass");
            static const char* passNames[] = { "Default", "Color Blend", "Fade Out", "ColorBlend + Fade Out", "Aurora", "DEFAULT_CLAMP", "COLOR_BLEND_CLAMP" };
            int currentPass = static_cast<int>(m_pMeshEffectPreview->Get_ShaderPass());

            if (ImGui::Combo("Mesh Pass", &currentPass, passNames, IM_ARRAYSIZE(passNames)))
            {
                m_pMeshEffectPreview->Set_ShaderPass(static_cast<CMeshEffect_Preview::MESH_EFFECT_PASS>(currentPass));
                CGameInstance::GetInstance()->Add_DebugMessage("Changed MeshEffect Pass: " + std::to_string(currentPass));
            }

            static int selectedMeshIdx = 0;

            // ColorBlend일 때만 Gradient 색상 UI 표시
            auto ePass = static_cast<CMeshEffect_Preview::MESH_EFFECT_PASS>(currentPass);
            // Mesh 선택 콤보
            const _uint meshCount = m_pMeshEffectPreview->Get_NumMeshes();
            if (meshCount > 0 && (ePass == CMeshEffect_Preview::MESH_EFFECT_PASS::COLOR_BLEND ||
                ePass == CMeshEffect_Preview::MESH_EFFECT_PASS::COLOR_BLEND_FADE_OUT || ePass == CMeshEffect_Preview::MESH_EFFECT_PASS::COLOR_BLEND_CLAMP))
            {
                ImGui::Text("Select Mesh Index");
                std::vector<std::string> meshNames;
                for (_uint i = 0; i < meshCount; ++i)
                    meshNames.push_back("Mesh " + std::to_string(i));

                std::vector<const char*> meshLabels;
                for (const auto& str : meshNames)
                    meshLabels.push_back(str.c_str());

                ImGui::Combo("Mesh", &selectedMeshIdx, meshLabels.data(), static_cast<int>(meshLabels.size()));
            }

            if (ePass == CMeshEffect_Preview::MESH_EFFECT_PASS::COLOR_BLEND ||
                ePass == CMeshEffect_Preview::MESH_EFFECT_PASS::COLOR_BLEND_FADE_OUT || ePass == CMeshEffect_Preview::MESH_EFFECT_PASS::COLOR_BLEND_CLAMP)
            {
                ImGui::TextDisabled("ColorBlend Gradient Colors");

                _float3 bright = m_pMeshEffectPreview->Get_GradientBrightColor(selectedMeshIdx);
                _float3 dark = m_pMeshEffectPreview->Get_GradientDarkColor(selectedMeshIdx);

                ImVec4 brightColor = ImVec4(bright.x, bright.y, bright.z, 1.0f);
                ImVec4 darkColor = ImVec4(dark.x, dark.y, dark.z, 1.0f);

                bool changed = false;
                changed |= ImGui::ColorEdit3("Bright Color", (float*)&brightColor);
                changed |= ImGui::ColorEdit3("Dark Color", (float*)&darkColor);

                if (changed)
                {
                    m_pMeshEffectPreview->Set_GradientColors(
                        selectedMeshIdx,
                        _float3(brightColor.x, brightColor.y, brightColor.z),
                        _float3(darkColor.x, darkColor.y, darkColor.z)
                    );
                    CGameInstance::GetInstance()->Add_DebugMessage("Updated mesh " + std::to_string(selectedMeshIdx) + " gradient colors");
                }
            }

            ImGui::EndTabItem();

            {
                WB_OIT wb = m_pMeshEffectPreview->Get_WBParams();   // 현재 값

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
                    m_pMeshEffectPreview->Set_WBParams(wb);
                }
            }
        }

        if (ImGui::BeginTabItem("Parent Track"))
        {
            ShowMeshTransformTrackEditor();
            ImGui::EndTabItem();
        }

        // 자식 트랙 (메쉬별)
        if (ImGui::BeginTabItem("Child Mesh Tracks"))
        {
            ShowChildMeshTransformTrackEditor(); // 새로 정의
            ImGui::EndTabItem();
        }

        ImGui::Separator();
        ImGui::TextDisabled("Global Track Settings");

        ImGui::DragFloat("Track Speed", &m_fMeshTrackSpeed, 0.05f, 0.0f, 10.0f, "%.2f");

        // 즉시 반영 (변경 감지로 최적화해도 됨)
        m_pMeshEffectPreview->Get_MeshEffectTrack()->Set_Speed(m_fMeshTrackSpeed);
        for (_uint m = 0; m < m_pMeshEffectPreview->Get_NumMeshes(); ++m)
        {
            for (_uint t = 0; t < m_pMeshEffectPreview->Get_TextureCount(m); ++t)
            {
                auto uv = m_pMeshEffectPreview->Get_UVTrack(m, t);
                if (uv) uv->Set_Speed(m_fMeshTrackSpeed);
            }
        }

        ImGui::EndTabBar();
    }

    const _uint numMeshes = m_pMeshEffectPreview->Get_NumMeshes();

    m_iSelectedMesh = std::min(m_iSelectedMesh, numMeshes ? numMeshes - 1 : 0);
    const string currentMesh = "Mesh " + std::to_string(m_iSelectedMesh);
    if (ImGui::BeginCombo("Mesh", currentMesh.c_str()))
    {
        for (_uint index = 0; index < numMeshes; ++index)
        {
            const string label = "Mesh " + std::to_string(index);
            if (ImGui::Selectable(label.c_str(), m_iSelectedMesh == index)) { m_iSelectedMesh = index; m_iSelectedTexture = 0; }
        }
        ImGui::EndCombo();
    }
    for (_uint meshIdx = 0; meshIdx < numMeshes; ++meshIdx)
    {
        if (meshIdx != m_iSelectedMesh) continue;
        std::string windowName = "MeshEditor [" + std::to_string(meshIdx) + "]";


        ImGui::PushID(meshIdx);
        if (ImGui::CollapsingHeader("Texture slots", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::TextColored(ImVec4(1, 1, 0.4f, 1), "Mesh [%d]", meshIdx);
            ImGui::Separator();

            _uint texCount = m_pMeshEffectPreview->Get_TextureCount(meshIdx);
            for (_uint texIdx = 0; texIdx < texCount; ++texIdx)
            {
                ImGui::PushID(texIdx);

                std::string texLabel = "Texture Slot [" + std::to_string(texIdx) + "]";
                if (ImGui::CollapsingHeader(texLabel.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
                {
                    // 삭제된 경우 루프 index 조정
                    if (ShowTextureSlotEditor(meshIdx, texIdx))
                    {
                        --texIdx;
                        texCount = m_pMeshEffectPreview->Get_TextureCount(meshIdx);
                        ImGui::PopID();
                        continue;
                    }

                    ShowUVTrackInline(meshIdx, texIdx);
                }

                ImGui::PopID();
            }

            ImGui::Spacing();
            if (ImGui::Button(("Add Texture Slot##" + std::to_string(meshIdx)).c_str()))
            {
                m_pMeshEffectPreview->Add_EmptyTextureSlot(meshIdx);
                CGameInstance::GetInstance()->Add_DebugMessage("Added texture slot to mesh: " + std::to_string(meshIdx));
            }
        }

        ImGui::PopID();
    }

    ImGui::Spacing();
    ImGui::Separator();
    if (ImGui::Button("Reset Entire MeshEffect State", ImVec2(-FLT_MIN, 0)))
    {
        if (m_pMeshEffectPreview)
        {
            m_pMeshEffectPreview->Reset_All_For_Tool(); // ← 완전 초기화 함수 호출
            m_pMeshEffectPreview->Respawn();           // 트랙 초기화 후 재적용
            CGameInstance::GetInstance()->Add_DebugMessage("MeshEffectPreview has been fully reset.");
        }
    }
}

void CEffectMeshEditor::ShowMeshModelSelector()
{
    static int selectedMainIdx = -1;
    static int selectedAdditionalIdx = -1;
    static char szFilter[128] = "";

    // ▶ 캐싱된 display용 이름 목록이 없거나 태그 수가 바뀌었을 때 업데이트
    static std::vector<std::string> cachedDisplayTags;
    static size_t lastTagCount = 0;
    if (cachedDisplayTags.size() != m_vecEffectMeshTags.size())
    {
        cachedDisplayTags.clear();
        for (const auto& tag : m_vecEffectMeshTags)
        {
            std::string rawTag = To_String(tag);
            std::string displayTag = rawTag;

            const std::string prefix = "Prototype_Component_EffectModel_";
            if (displayTag.find(prefix) == 0)
                displayTag = displayTag.substr(prefix.length());

            const std::string suffix = "_nonAnim";
            if (displayTag.length() > suffix.length() &&
                _stricmp(displayTag.c_str() + displayTag.length() - suffix.length(), suffix.c_str()) == 0)
            {
                displayTag = displayTag.substr(0, displayTag.length() - suffix.length());
            }

            cachedDisplayTags.push_back(displayTag);
        }
        lastTagCount = cachedDisplayTags.size();
    }

    ImGui::Text("Search Mesh Tag:");
    ImGui::SetNextItemWidth(250);
    ImGui::InputText("##MeshSearch", szFilter, IM_ARRAYSIZE(szFilter));
    ImGui::Spacing();
    ImGui::Separator();

    // Base Model Section
    ImGui::Text("Base Model (Replace)");
    ImGui::Separator();
    if (ImGui::BeginListBox("##BaseMeshList", ImVec2(-FLT_MIN, 10 * ImGui::GetTextLineHeightWithSpacing())))
    {
        for (int i = 0; i < cachedDisplayTags.size(); ++i)
        {
            const std::string& displayTag = cachedDisplayTags[i];

            if (strlen(szFilter) > 0 && displayTag.find(szFilter) == std::string::npos)
                continue;

            bool isSelected = (i == selectedMainIdx);
            if (ImGui::Selectable(displayTag.c_str(), isSelected))
                selectedMainIdx = i;

            if (isSelected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndListBox();
    }

    if (selectedMainIdx >= 0 && selectedMainIdx < cachedDisplayTags.size())
    {
        ImGui::TextDisabled("Selected: %s", cachedDisplayTags[selectedMainIdx].c_str());
    }

    ImGui::BeginDisabled(selectedMainIdx < 0);
    if (ImGui::Button("Apply as Base Model", ImVec2(-FLT_MIN, 0)))
    {
        m_pMeshEffectPreview->Replace_Model(m_vecEffectMeshTags[selectedMainIdx]);
        CGameInstance::GetInstance()->Add_DebugMessage("Replaced base mesh: " + To_String(m_vecEffectMeshTags[selectedMainIdx]));
    }
    ImGui::EndDisabled();

    ImGui::Spacing();
    ImGui::Separator();

    // Additional Model Section
    ImGui::Text("Additional Models (Append)");
    ImGui::Separator();
    if (ImGui::BeginListBox("##AdditionalMeshList", ImVec2(-FLT_MIN, 10 * ImGui::GetTextLineHeightWithSpacing())))
    {
        for (int i = 0; i < cachedDisplayTags.size(); ++i)
        {
            const std::string& displayTag = cachedDisplayTags[i];

            if (strlen(szFilter) > 0 && displayTag.find(szFilter) == std::string::npos)
                continue;

            bool isSelected = (i == selectedAdditionalIdx);
            if (ImGui::Selectable(displayTag.c_str(), isSelected))
                selectedAdditionalIdx = i;

            if (isSelected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndListBox();
    }

    if (selectedAdditionalIdx >= 0 && selectedAdditionalIdx < cachedDisplayTags.size())
    {
        ImGui::TextDisabled("Selected: %s", cachedDisplayTags[selectedAdditionalIdx].c_str());
    }

    ImGui::BeginDisabled(selectedAdditionalIdx < 0);
    if (ImGui::Button("Add as Additional Model", ImVec2(-FLT_MIN, 0)))
    {
        m_pMeshEffectPreview->Add_AdditionalModelUnit(m_vecEffectMeshTags[selectedAdditionalIdx]);
        CGameInstance::GetInstance()->Add_DebugMessage("Added additional mesh: " + To_String(m_vecEffectMeshTags[selectedAdditionalIdx]));
    }
    ImGui::EndDisabled();

    ImGui::Spacing();
    ImGui::Separator();

    if (ImGui::Button("Reset All Models", ImVec2(-FLT_MIN, 0)))
    {
        m_pMeshEffectPreview->Clear_AllModelUnits();
        CGameInstance::GetInstance()->Add_DebugMessage("Cleared all mesh units from MeshEffectPreview.");

        selectedMainIdx = -1;
        selectedAdditionalIdx = -1;
    }

    ImGui::Spacing();
    ImGui::Separator();
}

void CEffectMeshEditor::Apply_Texture(const wstring& tag)
{
    if (!m_pMeshEffectPreview || m_iSelectedMesh >= m_pMeshEffectPreview->Get_NumMeshes()) return;
    if (m_iSelectedTexture >= m_pMeshEffectPreview->Get_TextureCount(m_iSelectedMesh)) return;
    m_pMeshEffectPreview->Replace_Texture(m_iSelectedMesh, m_iSelectedTexture, tag);
}

bool CEffectMeshEditor::ShowTextureSlotEditor(_uint meshIdx, _uint texIdx)
{
    const auto tag = m_pMeshEffectPreview->Get_TextureTag(meshIdx, texIdx);
    ImGui::TextWrapped("%s", To_String(tag).c_str());
    if (ImGui::RadioButton("Image library target", m_iSelectedMesh == meshIdx && m_iSelectedTexture == texIdx))
    {
        m_iSelectedMesh = meshIdx;
        m_iSelectedTexture = texIdx;
    }
    ImGui::Button("Drop image here", ImVec2(-1, 32));
    wstring dropped;
    if (CEffectImageLibrary::Accept_TextureDrop(dropped)) m_pMeshEffectPreview->Replace_Texture(meshIdx, texIdx, dropped);
    if (ImGui::Button("Remove texture slot"))
    {
        m_pMeshEffectPreview->Remove_TextureSlot(meshIdx, texIdx);
        m_iSelectedTexture = 0;
        return true;
    }
    return false;
}

void CEffectMeshEditor::ShowUVTrackInline(_uint meshIdx, _uint texIdx)
{
    auto uvTrack = m_pMeshEffectPreview->Get_UVTrack(meshIdx, texIdx);
    if (!uvTrack) return;

    std::pair<_uint, _uint> key = std::make_pair(meshIdx, texIdx);
    std::vector<UVKeyframe>& keys = uvTrackCache[key];

    // 처음 접근 시 한번만 가져오기
    if (initialized.count(key) == 0)
    {
        uvTrack->Get_Keyframes(keys);
        initialized.insert(key);
    }

    for (int i = 0; i < static_cast<int>(keys.size()); ++i)
    {
        ImGui::PushID(i);

        bool bChanged = false;
        bChanged |= ImGui::DragFloat("Time", &keys[i].fTrackPosition, 0.05f);
        bChanged |= ImGui::DragFloat2("Offset", reinterpret_cast<float*>(&keys[i].vOffset), 0.01f);
        bChanged |= ImGui::DragFloat2("Scale", reinterpret_cast<float*>(&keys[i].vScale), 0.01f);
        float deg = XMConvertToDegrees(keys[i].fRotationZ);
        if (ImGui::DragFloat("RotZ (deg)", &deg, 1.0f)) // 1도 단위로 조절
        {
            keys[i].fRotationZ = XMConvertToRadians(deg);
            bChanged = true;
        }

        std::string easeLabel = std::string("Ease: ") + easingNames[static_cast<int>(keys[i].easeType)];
        if (ImGui::Button(easeLabel.c_str()))
            ImGui::OpenPopup(("EasePopup_" + std::to_string(i)).c_str());
        if (ImGui::BeginPopup(("EasePopup_" + std::to_string(i)).c_str()))
        {
            constexpr int COLS = 4;
            int count = 0;

            for (int e = 0; e < static_cast<int>(28); ++e)
            {
                EaseType type = static_cast<EaseType>(e);
                bool selected = (keys[i].easeType == type);

                ImGui::PushID(e);
                ImGui::BeginGroup();

                if (ImGui::Selectable(easingNames[e], selected, 0, ImVec2(120, 0)))
                {
                    keys[i].easeType = type;
                    bChanged = true;
                    ImGui::CloseCurrentPopup();
                }

                DrawEasePreview(type, ImVec2(120, 60));
                ImGui::EndGroup();

                if (selected)
                {
                    ImVec2 min = ImGui::GetItemRectMin();
                    ImVec2 max = ImGui::GetItemRectMax();
                    ImGui::GetWindowDrawList()->AddRect(min, max, IM_COL32(255, 255, 0, 255), 3.f);
                }

                ImGui::PopID();

                if (++count % COLS != 0)
                    ImGui::SameLine();
            }

            ImGui::EndPopup();
        }

        if (bChanged)
            m_pMeshEffectPreview->Replace_UVKeyframes(meshIdx, texIdx, keys);

        if (ImGui::Button("Delete##InlineUV"))
        {
            keys.erase(keys.begin() + i);
            m_pMeshEffectPreview->Replace_UVKeyframes(meshIdx, texIdx, keys);
            --i;
        }

        ImGui::Separator();
        ImGui::PopID();
    }

    if (ImGui::Button("Add UV Key"))
    {
        UVKeyframe k{};
        k.fTrackPosition = keys.empty() ? 0.f : keys.back().fTrackPosition + 1.f;
        k.vScale = { 1.f, 1.f };
        keys.push_back(k);

        m_pMeshEffectPreview->Replace_UVKeyframes(meshIdx, texIdx, keys);
        CGameInstance::GetInstance()->Add_DebugMessage("Added UV key to mesh: " + std::to_string(meshIdx));
    }

    ImGui::SameLine();

    if (ImGui::Button("Reload UV Keys"))
    {
        keys.clear();
        initialized.erase(key);
        uvTrack->Get_Keyframes(keys); // 강제로 다시 받아옴
        initialized.insert(key);      // 다시 넣어줌
    }
}

void CEffectMeshEditor::ShowMeshTransformTrackEditor()
{
    auto track = m_pMeshEffectPreview->Get_MeshEffectTrack();
    if (!track) return;

    ImGui::TextDisabled("Transform Keyframes");

    // === 키 리스트 ===
    for (int i = 0; i < m_EditTransformKeys.size(); ++i)
    {
        ImGui::PushID(i);
        ImGui::Text("Key %d", i);

        bool bChanged = false;
        bChanged |= ImGui::DragFloat("Time", &m_EditTransformKeys[i].fTrackPosition, 0.05f, 0.f, 100.0f, "%.2f");
        bChanged |= ImGui::DragFloat3("Pos", (float*)&m_EditTransformKeys[i].vPosition, 0.05f);
        bChanged |= ImGui::DragFloat3("Scale", (float*)&m_EditTransformKeys[i].vScale, 0.05f, 0.01f, 100.0f, "%.2f");
        XMFLOAT3 degRot = {
            XMConvertToDegrees(m_EditTransformKeys[i].vRotation.x),
            XMConvertToDegrees(m_EditTransformKeys[i].vRotation.y),
            XMConvertToDegrees(m_EditTransformKeys[i].vRotation.z)
        };

        if (ImGui::DragFloat3("Rot (deg)", &degRot.x, 1.0f))
        {
            m_EditTransformKeys[i].vRotation.x = XMConvertToRadians(degRot.x);
            m_EditTransformKeys[i].vRotation.y = XMConvertToRadians(degRot.y);
            m_EditTransformKeys[i].vRotation.z = XMConvertToRadians(degRot.z);
            bChanged = true;
        }

        // Alpha 슬라이더
        bChanged |= ImGui::SliderFloat("Alpha", &m_EditTransformKeys[i].fAlpha, 0.f, 1.f);

        // Ease 타입 콤보 + 미리보기
        std::string easeLabel = std::string("Ease: ") + easingNames[static_cast<int>(m_EditTransformKeys[i].easeType)];
        if (ImGui::Button(easeLabel.c_str()))
            ImGui::OpenPopup(("EasePopup_" + std::to_string(i)).c_str()); // 개별 키프레임마다 유니크 ID
        if (ImGui::BeginPopup(("EasePopup_" + std::to_string(i)).c_str()))
        {
            constexpr int COLS = 4;
            int count = 0;

            for (int e = 0; e < static_cast<int>(28); ++e)
            {
                EaseType type = static_cast<EaseType>(e);
                bool selected = (m_EditTransformKeys[i].easeType == type);

                ImGui::PushID(e);

                // 그룹 전체를 하나의 박스로 구성
                ImGui::BeginGroup();

                if (ImGui::Selectable(easingNames[e], selected, 0, ImVec2(120, 0)))
                {
                    m_EditTransformKeys[i].easeType = type;
                    bChanged = true; // 변경된 경우 플래그 설정
                    ImGui::CloseCurrentPopup();
                }

                DrawEasePreview(type, ImVec2(120, 60)); // 미리보기 커브

                ImGui::EndGroup();

                if (selected)
                {
                    ImVec2 min = ImGui::GetItemRectMin();
                    ImVec2 max = ImGui::GetItemRectMax();
                    ImGui::GetWindowDrawList()->AddRect(min, max, IM_COL32(255, 255, 0, 255), 3.f);
                }

                ImGui::PopID();

                // 4개마다 다음 줄로
                if (++count % COLS != 0)
                    ImGui::SameLine();
            }

            ImGui::EndPopup();
        }

        if (bChanged)
            m_pMeshEffectPreview->Replace_MeshEffectKeyframes(m_EditTransformKeys);

        if (ImGui::Button("Delete##TransformKey"))
        {
            m_EditTransformKeys.erase(m_EditTransformKeys.begin() + i);
            m_pMeshEffectPreview->Replace_MeshEffectKeyframes(m_EditTransformKeys);
            --i;
        }


        ImGui::Separator();
        ImGui::PopID();
    }

    ImGui::Spacing();
    ImGui::Separator();

    // === 키 추가 및 리로드 ===
    ImGui::TextDisabled("Keyframe Tools");

    if (ImGui::Button("Add Key"))
    {
        TransformKeyframe k{};
        k.fTrackPosition = m_EditTransformKeys.empty() ? 0.f : m_EditTransformKeys.back().fTrackPosition + 1.f;
        k.vScale = { 1.f, 1.f, 1.f };
        m_EditTransformKeys.push_back(k);

        m_pMeshEffectPreview->Replace_MeshEffectKeyframes(m_EditTransformKeys);
        CGameInstance::GetInstance()->Add_DebugMessage("Transform key added and applied immediately");
    }

    ImGui::SameLine();

    if (ImGui::Button("Reload From Track"))
    {
        track->Get_Keyframes(m_EditTransformKeys);
        m_pMeshEffectPreview->Replace_MeshEffectKeyframes(m_EditTransformKeys); // 즉시 반영
        CGameInstance::GetInstance()->Add_DebugMessage("Reloaded transform keyframes from current track");
    }

    static CTrailParticle::TRAIL_PARTICLE_DESC trailDesc{};
    static _float4 trailBloomColor = _float4(1.f, 1.f, 1.f, 1.f);
    static float trailBloomStrength = 0.f;
    static bool bChanged = false;

    // 무조건 trailUnit 불러오기 (단, bChanged가 false일 때만)
    if (!bChanged)
    {
        auto& trailUnits = m_pMeshEffectPreview->Get_TrailUnits();
        auto it = std::find_if(trailUnits.begin(), trailUnits.end(),
            [](const CMeshEffect_Preview::TrailUnit& unit) {
                return unit.followMeshIdx == -1;
            });

        if (it != trailUnits.end())
        {
            trailDesc = it->desc;
            trailBloomColor = it->vBloomColor;
            trailBloomStrength = it->fBloomStrength;
        }
    }

    ImGui::Separator();
    ImGui::TextDisabled("Trail Particle Settings");

    bChanged |= ImGui::DragInt("Trail Length", (int*)&trailDesc.trailLength, 1.f, 1, 1024);
    bChanged |= ImGui::ColorEdit4("Start Color", (float*)&trailDesc.vStartColor);
    bChanged |= ImGui::ColorEdit4("End Color", (float*)&trailDesc.vEndColor);
    bChanged |= ImGui::DragFloat2("Size", (float*)&trailDesc.vSize, 0.03f, 0.0001f, 1.0f);
    bChanged |= ImGui::ColorEdit4("Trail Bloom Color", (float*)&trailBloomColor);
    bChanged |= ImGui::SliderFloat("Trail Bloom Strength", &trailBloomStrength, 0.f, 1.f);

    if (ImGui::Button("Add Trail to This Mesh"))
    {
        CMeshEffect_Preview::TrailUnit unit{};
        unit.followMeshIdx = -1;
        unit.desc = trailDesc;
        unit.vBloomColor = trailBloomColor;
        unit.fBloomStrength = trailBloomStrength;

        m_pMeshEffectPreview->Add_TrailEffect(unit);
        bChanged = false; // 다시 초기화 가능하도록
    }

    if (ImGui::Button("Remove Trail from This Mesh"))
    {
        m_pMeshEffectPreview->Remove_TrailEffect(-1);
        bChanged = false; // 다시 초기화 가능하도록
    }
}

void CEffectMeshEditor::ShowChildMeshTransformTrackEditor()
{
    auto track = m_pMeshEffectPreview->Get_MeshEffectTrack();
    if (!track) return;

    static int selectedMeshIdx = 0;
    _uint numMeshes = m_pMeshEffectPreview->Get_NumMeshes();

    // 콤보로 메쉬 선택
    if (ImGui::BeginCombo("Mesh Index", std::to_string(selectedMeshIdx).c_str()))
    {
        for (_uint i = 0; i < numMeshes; ++i)
        {
            bool selected = (selectedMeshIdx == i);
            if (ImGui::Selectable(std::to_string(i).c_str(), selected))
                selectedMeshIdx = i;
            if (selected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    if (selectedMeshIdx >= m_EditMeshTransformKeys.size())
        m_EditMeshTransformKeys.resize(selectedMeshIdx + 1);

    auto& keyList = m_EditMeshTransformKeys[selectedMeshIdx];

    bool changed = false;

    _float4 currentColor = m_pMeshEffectPreview->Get_BloomColor(selectedMeshIdx);
    if (changed |= ImGui::ColorEdit4("Bloom Color", reinterpret_cast<float*>(&currentColor)))
    {
        m_pMeshEffectPreview->Set_BloomColor(selectedMeshIdx, currentColor);
    }

    // Bloom 강도
    float currentStrength = m_pMeshEffectPreview->Get_BloomStrength(selectedMeshIdx);
    if (changed |= ImGui::SliderFloat("Bloom Strength", &currentStrength, 0.f, 1.f))
    {
        m_pMeshEffectPreview->Set_BloomStrength(selectedMeshIdx, currentStrength);
    }

    // Bloom 강도
    float currentEmissiveStrength = m_pMeshEffectPreview->Get_EmissiveStrength(selectedMeshIdx);
    if (changed |= ImGui::SliderFloat("Emissive Strength", &currentEmissiveStrength, 0.f, 1.f))
    {
        m_pMeshEffectPreview->Set_EmissiveStrength(selectedMeshIdx, currentEmissiveStrength);
    }

    for (int i = 0; i < keyList.size(); ++i)
    {
        ImGui::PushID(i);
        ImGui::Text("Key %d", i);


        changed |= ImGui::DragFloat("Time", &keyList[i].fTrackPosition, 0.05f, 0.f, 100.0f, "%.2f");
        changed |= ImGui::DragFloat3("Pos", (float*)&keyList[i].vPosition, 0.05f);
        changed |= ImGui::DragFloat3("Scale", (float*)&keyList[i].vScale, 0.05f, 0.001f, 100.0f);

        XMFLOAT3 degRot = {
            XMConvertToDegrees(keyList[i].vRotation.x),
            XMConvertToDegrees(keyList[i].vRotation.y),
            XMConvertToDegrees(keyList[i].vRotation.z)
        };

        if (ImGui::DragFloat3("Rot (deg)", &degRot.x, 1.0f))
        {
            keyList[i].vRotation.x = XMConvertToRadians(degRot.x);
            keyList[i].vRotation.y = XMConvertToRadians(degRot.y);
            keyList[i].vRotation.z = XMConvertToRadians(degRot.z);
            changed = true;
        }

        changed |= ImGui::SliderFloat("Alpha", &keyList[i].fAlpha, 0.f, 1.f);

        int ease = static_cast<int>(keyList[i].easeType);
        std::string easeLabel = std::string("Ease: ") + easingNames[ease];
        if (ImGui::Button(easeLabel.c_str()))
            ImGui::OpenPopup(("EasePopup_" + std::to_string(i)).c_str());
        if (ImGui::BeginPopup(("EasePopup_" + std::to_string(i)).c_str()))
        {
            constexpr int COLS = 4;
            int count = 0;
            for (int e = 0; e < 28; ++e)
            {
                EaseType type = static_cast<EaseType>(e);
                bool selected = (keyList[i].easeType == type);
                ImGui::PushID(e);
                ImGui::BeginGroup();
                if (ImGui::Selectable(easingNames[e], selected, 0, ImVec2(120, 0)))
                {
                    keyList[i].easeType = type;
                    changed = true;
                    ImGui::CloseCurrentPopup();
                }
                DrawEasePreview(type, ImVec2(120, 60));
                ImGui::EndGroup();
                if (selected)
                {
                    ImVec2 min = ImGui::GetItemRectMin();
                    ImVec2 max = ImGui::GetItemRectMax();
                    ImGui::GetWindowDrawList()->AddRect(min, max, IM_COL32(255, 255, 0, 255), 3.f);
                }
                ImGui::PopID();
                if (++count % COLS != 0) ImGui::SameLine();
            }
            ImGui::EndPopup();
        }

        if (changed)
        {
            if (!track->Has_ChildTransform(selectedMeshIdx))
                track->Create_ChildTransform(selectedMeshIdx);

            track->Set_ChildKeyframes(selectedMeshIdx, keyList);
        }

        if (ImGui::Button("Delete##ChildKey"))
        {
            keyList.erase(keyList.begin() + i);
            track->Set_ChildKeyframes(selectedMeshIdx, keyList);
            --i;
        }

        if (changed)
        {
            if (!track->Has_ChildTransform(selectedMeshIdx))
                track->Create_ChildTransform(selectedMeshIdx);

            track->Set_ChildKeyframes(selectedMeshIdx, keyList);
            m_pMeshEffectPreview->Respawn(); // 즉시 반영!
        }

        ImGui::Separator();
        ImGui::PopID();
    }

    if (ImGui::Button("Add Child Key"))
    {
        TransformKeyframe key{};
        key.fTrackPosition = keyList.empty() ? 0.f : keyList.back().fTrackPosition + 1.f;
        key.vScale = { 1.f, 1.f, 1.f };
        keyList.push_back(key);
        track->Set_ChildKeyframes(selectedMeshIdx, keyList);
        CGameInstance::GetInstance()->Add_DebugMessage("Added child transform key to mesh " + std::to_string(selectedMeshIdx));
        m_pMeshEffectPreview->Respawn();
    }

    ImGui::SameLine();

    if (ImGui::Button("Reload From Track"))
    {
        // 트랙에서 다시 불러오기
        if (selectedMeshIdx < m_EditMeshTransformKeys.size())
            track->Get_ChildKeyframes(selectedMeshIdx, m_EditMeshTransformKeys[selectedMeshIdx]);
    }

    if (ImGui::Button("Remove Additional Model Unit"))
    {
        // Main 모델은 0 ~ baseMeshCount - 1까지, Additional은 그 뒤부터
        const _uint baseMeshCount = m_pMeshEffectPreview->Get_BaseModelMeshCount();
        const _uint totalMeshCount = m_pMeshEffectPreview->Get_NumMeshes();

        if (selectedMeshIdx >= static_cast<_int>(baseMeshCount))
        {
            const _uint additionalIdx = selectedMeshIdx - baseMeshCount;

            m_pMeshEffectPreview->Remove_AdditionalModelUnit(additionalIdx);

            // 메시 인덱스 감소 필요
            selectedMeshIdx = 0;

            CGameInstance::GetInstance()->Add_DebugMessage("Removed additional model unit at index " + std::to_string(additionalIdx));
        }
        else
        {
            CGameInstance::GetInstance()->Add_DebugMessage("Cannot remove base model unit.");
        }
    }

    auto& trailUnits = m_pMeshEffectPreview->Get_TrailUnits();
    auto it = std::find_if(trailUnits.begin(), trailUnits.end(),
        [&](const CMeshEffect_Preview::TrailUnit& unit)
        {
            return unit.followMeshIdx == selectedMeshIdx;
        });

    static CTrailParticle::TRAIL_PARTICLE_DESC trailDesc{};
    static _float4 trailBloomColor = _float4(1.f, 1.f, 1.f, 1.f);
    static float trailBloomStrength = 0.f;

    // Trail 유닛 존재 시, 값 가져와서 UI 반영
    if (it != trailUnits.end())
    {
        trailDesc = it->desc;
        trailBloomColor = it->vBloomColor;
        trailBloomStrength = it->fBloomStrength;

        ImGui::Text("Status: Trail Exists on this Mesh");
    }
    else
    {
        ImGui::Text("Status: No Trail Assigned to this Mesh");
    }

    ImGui::DragInt("Trail Length", (int*)&trailDesc.trailLength, 1.f, 1, 1024);
    ImGui::SliderFloat("Lifetime", &trailDesc.fMaxLifetime, 0.1f, 20.f);
    ImGui::ColorEdit4("Start Color", (float*)&trailDesc.vStartColor);
    ImGui::ColorEdit4("End Color", (float*)&trailDesc.vEndColor);
    ImGui::DragFloat2("Size", (float*)&trailDesc.vSize, 0.03f, 0.0001f, 1.0f);
    ImGui::ColorEdit4("Trail Bloom Color", (float*)&trailBloomColor);
    ImGui::SliderFloat("Trail Bloom Strength", &trailBloomStrength, 0.f, 1.f);


    // 메시 인덱스별 Trail 추가 버튼
    if (ImGui::Button("Add Trail to This Mesh"))
    {
        CMeshEffect_Preview::TrailUnit unit{};
        unit.followMeshIdx = selectedMeshIdx;         // ← 자식 트랜스폼 지정
        unit.desc = trailDesc;
        unit.vBloomColor = trailBloomColor;
        unit.fBloomStrength = trailBloomStrength;

        m_pMeshEffectPreview->Add_TrailEffect(unit);
    }

    if (ImGui::Button("Remove Trail from This Mesh"))
    {
        m_pMeshEffectPreview->Remove_TrailEffect(selectedMeshIdx);
    }
}

void CEffectMeshEditor::ShowMeshPresetManager()
{
    ImGui::Begin("Presets");

    static char szPresetName[64] = "";
    static bool bSetFocus = false;

    if (ImGui::Button("Save New Preset") || (CGameInstance::GetInstance()->Key_Pressing(DIK_LCONTROL) && CGameInstance::GetInstance()->Key_Down(DIK_S)))
    {
        ImGui::OpenPopup("SaveMeshPresetPopup");
        bSetFocus = true;
    }

    if (ImGui::BeginPopup("SaveMeshPresetPopup"))
    {
        static int selectedIdx = -1;

        ImGui::Text("Enter preset name:");
        if (bSetFocus)
        {
            ImGui::SetKeyboardFocusHere();
            bSetFocus = false;
        }

        bool bConfirmed = ImGui::InputText("Preset Name", szPresetName, IM_ARRAYSIZE(szPresetName), ImGuiInputTextFlags_EnterReturnsTrue);

        // Combo: 기존 프리셋에서 덮어쓸 대상 선택
        if (ImGui::BeginCombo("Overwrite Existing", selectedIdx >= 0 ? To_String(m_Presets.MeshPresets[selectedIdx].GameObjectName).c_str() : "None"))
        {
            for (int i = 0; i < (int)m_Presets.MeshPresets.size(); ++i)
            {
                bool isSelected = (i == selectedIdx);
                std::string displayName = To_String(m_Presets.MeshPresets[i].GameObjectName);
                if (ImGui::Selectable(displayName.c_str(), isSelected))
                {
                    selectedIdx = i;
                    // 선택하면 자동으로 이름 입력창에도 반영
                    strncpy_s(szPresetName, To_String(m_Presets.MeshPresets[i].GameObjectName).c_str(), IM_ARRAYSIZE(szPresetName));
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

                NamedMeshPreset preset;
                preset.GameObjectName = szName;
                preset.ModelComponentName = m_pMeshEffectPreview->Get_ModelComponentName();
                preset.TextureComponentNamePerMesh = m_pMeshEffectPreview->Get_TextureComponentNames();
                m_pMeshEffectPreview->Get_MeshEffectTrack()->Get_Keyframes(preset.TransformKeyframes);
                preset.UVKeyframesPerMesh = m_pMeshEffectPreview->Get_AllUVKeyframes();
                m_pMeshEffectPreview->Get_MeshEffectTrack()->Get_Speed(preset.fTrackSpeed);
                preset.ePass = m_pMeshEffectPreview->Get_ShaderPass();
                preset.GradientBrightColors = m_pMeshEffectPreview->Get_GradientBrightColors();
                preset.GradientDarkColors = m_pMeshEffectPreview->Get_GradientDarkColors();
                preset.ChildTransformKeyframes = m_EditMeshTransformKeys;
                preset.BloomColorPerMesh = m_pMeshEffectPreview->Get_AllBloomColors();
                preset.BloomStrengthPerMesh = m_pMeshEffectPreview->Get_AllBloomStrengths();
                preset.EmissiveStrengthPerMesh = m_pMeshEffectPreview->Get_AllEmissiveStrengths();

                for (const auto& tag : m_pMeshEffectPreview->Get_AdditionalModelTags())
                {
                    preset.AdditionalModelComponentName.push_back(tag);
                }

                bool replaced = false;

                // 덮어쓰기 여부 확인
                if (selectedIdx >= 0 &&
                    m_Presets.MeshPresets[selectedIdx].GameObjectName == szName)
                {
                    m_Presets.MeshPresets[selectedIdx] = preset;
                    replaced = true;
                }
                else
                {
                    m_Presets.MeshPresets.push_back(preset);
                }

                CEffectPresetSerializer::SaveJsonPreset_MeshEffect("MeshPreset_" + std::string(szPresetName), m_Presets, m_pMeshEffectPreview);
                CGameInstance::GetInstance()->Add_DebugMessage(std::string(replaced ? "[Overwritten] " : "[Saved] ") + szPresetName);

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
    ImGui::Text("Available MeshPreset JSONs in Folder");

    static char meshSearchBuffer[128] = "";
    ImGui::InputText("Search", meshSearchBuffer, IM_ARRAYSIZE(meshSearchBuffer));

    static int selectedJsonIdx = -1;
    static std::vector<std::string> meshPresetFiles;

    meshPresetFiles.clear();
    for (const auto& entry : std::filesystem::directory_iterator("../Bin/DataFiles/EffectPresets/"))
    {
        if (entry.path().extension() == ".json")
        {
            std::string filename = entry.path().filename().string();
            if (filename.find("MeshPreset_") != std::string::npos &&
                (std::strlen(meshSearchBuffer) == 0 || filename.find(meshSearchBuffer) != std::string::npos))
            {
                meshPresetFiles.push_back(filename);
            }
        }
    }

    static int pendingDeleteIndex = -1;
    static std::string pendingDeleteFullPath;

    if (ImGui::BeginListBox("##MeshPresetFiles", ImVec2(400, 150)))
    {
        for (int i = 0; i < meshPresetFiles.size(); ++i)
        {
            ImGui::PushID(i);
            bool isSelected = (i == selectedJsonIdx);
            if (ImGui::Selectable(meshPresetFiles[i].c_str(), isSelected, ImGuiSelectableFlags_None, ImVec2(300, 0)))
            {
                selectedJsonIdx = i;

                PresetStorage loaded;
                std::string fileOnly = meshPresetFiles[i];
                fileOnly = fileOnly.substr(0, fileOnly.find(".json"));
                CEffectPresetSerializer::LoadJsonPreset_MeshEffect(fileOnly, loaded, m_pMeshEffectPreview);

                if (!loaded.MeshPresets.empty())
                {
                    auto& preset = loaded.MeshPresets.front();
                    m_pMeshEffectPreview->Clear_AllModelUnits();
                    m_pMeshEffectPreview->Replace_Model(preset.ModelComponentName);
                    m_pMeshEffectPreview->Set_ShaderPass(preset.ePass);
                    for (_uint mesh = 0; mesh < preset.TextureComponentNamePerMesh.size(); ++mesh)
                    {
                        for (_uint tex = 0; tex < preset.TextureComponentNamePerMesh[mesh].size(); ++tex)
                        {
                            m_pMeshEffectPreview->Replace_Texture(mesh, tex, preset.TextureComponentNamePerMesh[mesh][tex]);
                            if (mesh < preset.UVKeyframesPerMesh.size() && tex < preset.UVKeyframesPerMesh[mesh].size())
                                m_pMeshEffectPreview->Replace_UVKeyframes(mesh, tex, preset.UVKeyframesPerMesh[mesh][tex]);
                        }
                    }
                    m_pMeshEffectPreview->Replace_MeshEffectKeyframes(preset.TransformKeyframes);
                    m_pMeshEffectPreview->Get_MeshEffectTrack()->Set_Speed(preset.fTrackSpeed);
                    m_EditMeshTransformKeys = preset.ChildTransformKeyframes;
                    m_pMeshEffectPreview->Get_MeshEffectTrack()->Set_AllChildTransformKeyframes(preset.ChildTransformKeyframes);
                    m_fMeshTrackSpeed = preset.fTrackSpeed;

                    for (_uint mesh = 0; mesh < preset.BloomColorPerMesh.size(); ++mesh)
                        m_pMeshEffectPreview->Set_GradientColors(mesh, preset.GradientBrightColors[mesh], preset.GradientDarkColors[mesh]);

                    for (_uint mesh = 0; mesh < preset.BloomColorPerMesh.size(); ++mesh)
                        m_pMeshEffectPreview->Set_BloomColor(mesh, preset.BloomColorPerMesh[mesh]);

                    for (_uint mesh = 0; mesh < preset.BloomStrengthPerMesh.size(); ++mesh)
                        m_pMeshEffectPreview->Set_BloomStrength(mesh, preset.BloomStrengthPerMesh[mesh]);

                    for (_uint mesh = 0; mesh < preset.EmissiveStrengthPerMesh.size(); ++mesh)
                        m_pMeshEffectPreview->Set_EmissiveStrength(mesh, preset.EmissiveStrengthPerMesh[mesh]);

                    for (const auto& tag : preset.AdditionalModelComponentName)
                    {
                        m_pMeshEffectPreview->Add_AdditionalModelUnit(tag);
                    }

                    for (const auto& unit : preset.TrailUnits)
                    {
                        m_pMeshEffectPreview->Add_TrailEffect(unit);
                    }


                    m_pMeshEffectPreview->Respawn();

                    // 중복 체크 후 In-Memory에 추가
                    bool exists = std::any_of(m_Presets.MeshPresets.begin(), m_Presets.MeshPresets.end(),
                        [&](const NamedMeshPreset& p) { return p.GameObjectName == preset.GameObjectName; });

                    if (!exists)
                    {
                        m_Presets.MeshPresets.push_back(preset);
                        CGameInstance::GetInstance()->Add_DebugMessage("Preset added to memory: " + To_String(preset.GameObjectName));
                    }
                }
            }

            ImGui::SameLine();
            if (ImGui::SmallButton("Delete"))
            {
                pendingDeleteIndex = i;
                pendingDeleteFullPath = "../Bin/DataFiles/EffectPresets/" + meshPresetFiles[i];
                ImGui::OpenPopup("ConfirmMeshFileDeletePopup");
            }

            if (ImGui::BeginPopup("ConfirmMeshFileDeletePopup"))
            {
                if (pendingDeleteIndex >= 0 && pendingDeleteIndex < meshPresetFiles.size())
                {
                    const std::string& file = meshPresetFiles[pendingDeleteIndex];
                    ImGui::Text("Are you sure you want to delete:");
                    ImGui::TextColored(ImVec4(1.f, 0.5f, 0.5f, 1.f), "%s", file.c_str());

                    if (ImGui::Button("Yes") || CGameInstance::GetInstance()->Key_Down(DIK_RETURN))
                    {
                        if (std::filesystem::exists(pendingDeleteFullPath))
                        {
                            if (!MoveToRecycleBin(pendingDeleteFullPath))
                                CGameInstance::GetInstance()->Add_DebugMessage("Failed to move to Recycle Bin : File in use or insufficient permission");
                            else
                                CGameInstance::GetInstance()->Add_DebugMessage("Moved to Recycle Bin : " + file);
                        }
                        pendingDeleteIndex = -1;
                        selectedJsonIdx = -1;
                        pendingDeleteFullPath.clear();
                        ImGui::CloseCurrentPopup();
                    }

                    ImGui::SameLine();
                    if (ImGui::Button("Cancel") || CGameInstance::GetInstance()->Key_Down(DIK_BACKSPACE))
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

    ImGui::Separator();
    ImGui::Text("In-Memory Mesh Presets");
    auto& list = m_Presets.MeshPresets;
    static int pendingRemoveIndex = -1;

    for (int i = 0; i < list.size(); ++i)
    {
        ImGui::PushID(i);
        ImGui::BulletText("%s", To_String(list[i].GameObjectName).c_str());

        ImGui::SameLine(200);
        if (ImGui::Button("Load"))
        {
            m_pMeshEffectPreview->Clear_AllModelUnits();
            m_pMeshEffectPreview->Replace_Model(list[i].ModelComponentName);
            m_pMeshEffectPreview->Set_ShaderPass(list[i].ePass);
            for (_uint mesh = 0; mesh < list[i].TextureComponentNamePerMesh.size(); ++mesh)
            {
                for (_uint tex = 0; tex < list[i].TextureComponentNamePerMesh[mesh].size(); ++tex)
                {
                    m_pMeshEffectPreview->Replace_Texture(mesh, tex, list[i].TextureComponentNamePerMesh[mesh][tex]);
                    if (mesh < list[i].UVKeyframesPerMesh.size() && tex < list[i].UVKeyframesPerMesh[mesh].size())
                        m_pMeshEffectPreview->Replace_UVKeyframes(mesh, tex, list[i].UVKeyframesPerMesh[mesh][tex]);
                }
            }
            m_pMeshEffectPreview->Replace_MeshEffectKeyframes(list[i].TransformKeyframes);
            m_pMeshEffectPreview->Get_MeshEffectTrack()->Set_Speed(list[i].fTrackSpeed);
            m_EditMeshTransformKeys = list[i].ChildTransformKeyframes;
            m_pMeshEffectPreview->Get_MeshEffectTrack()->Set_AllChildTransformKeyframes(list[i].ChildTransformKeyframes);
            m_fMeshTrackSpeed = list[i].fTrackSpeed;

            for (_uint mesh = 0; mesh < list[i].BloomColorPerMesh.size(); ++mesh)
                m_pMeshEffectPreview->Set_BloomColor(mesh, list[i].BloomColorPerMesh[mesh]);

            for (_uint mesh = 0; mesh < list[i].BloomStrengthPerMesh.size(); ++mesh)
                m_pMeshEffectPreview->Set_BloomStrength(mesh, list[i].BloomStrengthPerMesh[mesh]);

            for (_uint mesh = 0; mesh < list[i].EmissiveStrengthPerMesh.size(); ++mesh)
                m_pMeshEffectPreview->Set_EmissiveStrength(mesh, list[i].EmissiveStrengthPerMesh[mesh]);

            for (const auto& tag : list[i].AdditionalModelComponentName)
            {
                m_pMeshEffectPreview->Add_AdditionalModelUnit(tag);
            }

            for (const auto& unit : list[i].TrailUnits)
            {
                m_pMeshEffectPreview->Add_TrailEffect(unit);
            }

            m_pMeshEffectPreview->Respawn();
        }

        ImGui::SameLine();
        if (ImGui::Button("SaveJson")) {
            std::string fileName = "MeshPreset_" + To_String(list[i].GameObjectName);
            CEffectPresetSerializer::SaveJsonPreset_MeshEffect(fileName, m_Presets, m_pMeshEffectPreview);
        }

        ImGui::SameLine();
        if (ImGui::Button("X")) {
            pendingRemoveIndex = i;
            ImGui::OpenPopup("ConfirmRemoveMeshPreset");
        }

        if (ImGui::BeginPopup("ConfirmRemoveMeshPreset"))
        {
            if (pendingRemoveIndex >= 0 && pendingRemoveIndex < list.size())
            {
                std::string name = To_String(list[pendingRemoveIndex].GameObjectName);
                ImGui::Text("Are you sure you want to delete '%s'?", name.c_str());

                if (ImGui::Button("Yes") || CGameInstance::GetInstance()->Key_Down(DIK_RETURN)) {
                    list.erase(list.begin() + pendingRemoveIndex);
                    pendingRemoveIndex = -1;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel") || CGameInstance::GetInstance()->Key_Down(DIK_BACKSPACE)) {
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

void CEffectMeshEditor::UpdateDisplayTags()
{
    m_vecDisplayTags.clear();
    for (const auto& tagWStr : m_vecEffectMeshTags)
    {
        std::string rawTag = To_String(tagWStr);
        std::string displayTag = rawTag;

        const std::string prefix = "Prototype_Component_EffectModel_";
        if (displayTag.find(prefix) == 0)
            displayTag = displayTag.substr(prefix.length());

        const std::string suffix = "_nonAnim";
        if (displayTag.length() > suffix.length() &&
            _stricmp(displayTag.c_str() + displayTag.length() - suffix.length(), suffix.c_str()) == 0)
        {
            displayTag = displayTag.substr(0, displayTag.length() - suffix.length());
        }

        m_vecDisplayTags.push_back(std::move(displayTag));
    }
}

#endif
