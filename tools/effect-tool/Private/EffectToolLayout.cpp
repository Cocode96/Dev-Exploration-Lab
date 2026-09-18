#include "EffectToolLayout.h"
#include "GameInstance.h"
#include "Effect_Tool.h"
#include "imgui_internal.h"

void CEffectToolLayout::Initialize()
{
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding = {10.0f, 8.0f};
    style.FramePadding = {7.0f, 4.0f};
    style.CellPadding = {8.0f, 4.0f};
    style.ItemSpacing = {8.0f, 6.0f};
    style.ItemInnerSpacing = {6.0f, 4.0f};
    style.IndentSpacing = 18.0f;
    style.ScrollbarSize = 12.0f;
    style.GrabMinSize = 10.0f;
    style.WindowRounding = 6.0f;
    style.ChildRounding = 7.0f;
    style.FrameRounding = 5.0f;
    style.PopupRounding = 7.0f;
    style.ScrollbarRounding = 10.0f;
    style.GrabRounding = 10.0f;
    style.TabRounding = 4.0f;
    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.TabBorderSize = 0.0f;

    auto color = [](int r, int g, int b, float a = 1.f) { return ImVec4(r / 255.f, g / 255.f, b / 255.f, a); };
    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text] = color(229, 231, 232);
    colors[ImGuiCol_TextDisabled] = color(161, 170, 174);
    colors[ImGuiCol_WindowBg] = color(34, 38, 41);
    colors[ImGuiCol_ChildBg] = color(25, 28, 30);
    colors[ImGuiCol_PopupBg] = color(34, 38, 41);
    colors[ImGuiCol_Border] = color(56, 62, 66);
    colors[ImGuiCol_BorderShadow] = color(0, 0, 0, 0.f);
    colors[ImGuiCol_FrameBg] = color(25, 28, 30);
    colors[ImGuiCol_FrameBgHovered] = color(45, 50, 53);
    colors[ImGuiCol_FrameBgActive] = color(51, 65, 61);
    colors[ImGuiCol_TitleBg] = color(25, 28, 30);
    colors[ImGuiCol_TitleBgActive] = color(34, 38, 41);
    colors[ImGuiCol_TitleBgCollapsed] = color(25, 28, 30);
    colors[ImGuiCol_MenuBarBg] = color(25, 28, 30);
    colors[ImGuiCol_ScrollbarBg] = color(25, 28, 30);
    colors[ImGuiCol_ScrollbarGrab] = color(66, 74, 78);
    colors[ImGuiCol_ScrollbarGrabHovered] = color(86, 96, 99);
    colors[ImGuiCol_ScrollbarGrabActive] = color(105, 117, 119);
    colors[ImGuiCol_CheckMark] = color(110, 211, 189);
    colors[ImGuiCol_SliderGrab] = color(110, 211, 189);
    colors[ImGuiCol_SliderGrabActive] = color(140, 231, 211);
    colors[ImGuiCol_Button] = color(45, 50, 53);
    colors[ImGuiCol_ButtonHovered] = color(53, 72, 66);
    colors[ImGuiCol_ButtonActive] = color(59, 93, 81);
    colors[ImGuiCol_Header] = color(41, 62, 57);
    colors[ImGuiCol_HeaderHovered] = color(53, 77, 69);
    colors[ImGuiCol_HeaderActive] = color(60, 88, 77);
    colors[ImGuiCol_Separator] = color(56, 62, 66);
    colors[ImGuiCol_SeparatorHovered] = color(80, 132, 118);
    colors[ImGuiCol_SeparatorActive] = color(110, 211, 189);
    colors[ImGuiCol_Tab] = color(25, 28, 30);
    colors[ImGuiCol_TabHovered] = color(53, 77, 69);
    colors[ImGuiCol_TabSelected] = color(41, 62, 57);
    colors[ImGuiCol_TabSelectedOverline] = color(110, 211, 189);
    colors[ImGuiCol_TabDimmed] = color(25, 28, 30);
    colors[ImGuiCol_TabDimmedSelected] = color(34, 38, 41);
    colors[ImGuiCol_TabDimmedSelectedOverline] = color(80, 132, 118);
    colors[ImGuiCol_TableHeaderBg] = color(34, 38, 41);
    colors[ImGuiCol_TableRowBgAlt] = color(45, 50, 53, .45f);
    colors[ImGuiCol_NavCursor] = color(110, 211, 189);
    colors[ImGuiCol_DockingPreview] = color(110, 211, 189, .35f);
    colors[ImGuiCol_TextSelectedBg] = color(110, 211, 189, .25f);
    colors[ImGuiCol_DragDropTarget] = color(110, 211, 189);
}

void CEffectToolLayout::Begin_Frame(CEffect_Tool& tool)
{
    if (ImGui::BeginMainMenuBar())
    {
        ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark), "EFFECT TOOL");
        ImGui::Separator();
        tool.Render_Toolbar();
        if (ImGui::BeginMenu("Workspace"))
        {
            if (ImGui::MenuItem("Reset layout")) m_bResetLayout = true;
            ImGui::MenuItem("Ground grid", nullptr, &m_bShowGrid);
            ImGui::EndMenu();
        }
        const string frameRate = std::to_string(static_cast<int>(ImGui::GetIO().Framerate)) + " FPS";
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - ImGui::CalcTextSize(frameRate.c_str()).x - 20.f);
        ImGui::TextDisabled("%s", frameRate.c_str());
        ImGui::EndMainMenuBar();
    }
    const auto dockSpace = ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);
    if (!m_bCheckedLayout)
    {
        auto node = ImGui::DockBuilderGetNode(dockSpace);
        m_bResetLayout = !node || !node->IsSplitNode();
        m_bCheckedLayout = true;
    }
    if (m_bResetLayout)
    {
        Reset_Layout(dockSpace);
        m_bResetLayout = false;
    }
}

void CEffectToolLayout::Reset_Layout(ImGuiID dockSpace)
{
    ImGui::DockBuilderRemoveNode(dockSpace);
    ImGui::DockBuilderAddNode(dockSpace, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodePos(dockSpace, ImGui::GetMainViewport()->WorkPos);
    ImGui::DockBuilderSetNodeSize(dockSpace, ImGui::GetMainViewport()->WorkSize);
    ImGuiID center = dockSpace;
    const ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.32f, nullptr, &center);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.32f, nullptr, &center);
    ImGuiID properties = right;
    const ImGuiID presets = ImGui::DockBuilderSplitNode(properties, ImGuiDir_Down, 0.31f, nullptr, &properties);
    ImGui::DockBuilderDockWindow("Properties", properties);
    ImGui::DockBuilderDockWindow("Images", bottom);
    ImGui::DockBuilderDockWindow("Preview", center);
    for (const char* name : { "Presets", "Camera Debug", "Fog Settings", "Trigger Preset Creator" })
        ImGui::DockBuilderDockWindow(name, presets);
    ImGui::DockBuilderFinish(dockSpace);
}

void CEffectToolLayout::Render_Preview()
{
    m_bPreviewHovered = false;
    if (ImGui::Begin("Preview", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
    {
        ImGui::TextDisabled("SPACE  Replay    |    TAB  Camera    |    WASD  Move");
        ImGui::Separator();
        const ImVec2 available = ImGui::GetContentRegionAvail();
        const float scale = std::min(available.x / g_iWinSizeX, available.y / g_iWinSizeY);
        m_PreviewSize = ImVec2(g_iWinSizeX * scale, g_iWinSizeY * scale);
        const ImVec2 cursor = ImGui::GetCursorScreenPos();
        m_PreviewOrigin = ImVec2(cursor.x + (available.x - m_PreviewSize.x) * .5f, cursor.y + (available.y - m_PreviewSize.y) * .5f);
        auto draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(cursor, ImVec2(cursor.x + available.x, cursor.y + available.y), IM_COL32(26, 27, 28, 255));
        auto scene = CGameInstance::GetInstance()->Get_SRV(L"Target_BackBuffer");
        if (scene && scale > 0)
        {
            draw->AddImage((ImTextureID)scene.Get(), m_PreviewOrigin, ImVec2(m_PreviewOrigin.x + m_PreviewSize.x, m_PreviewOrigin.y + m_PreviewSize.y));
            if (m_bShowGrid) Draw_Grid();
        }
        ImGui::InvisibleButton("##Scene", available);
        m_bPreviewHovered = ImGui::IsItemHovered() && !ImGui::GetIO().WantTextInput;
        ImGui::GetWindowDrawList()->AddText(ImVec2(cursor.x + 12, cursor.y + available.y - 24),
            IM_COL32(161, 170, 174, 255), "PERSPECTIVE    /    DX11");
    }
    ImGui::End();
}

void CEffectToolLayout::Draw_Grid()
{
    auto game = CGameInstance::GetInstance();
    const auto view = XMLoadFloat4x4(game->Get_Transform_Float4x4(CPipeLine::D3DTS_VIEW));
    const auto projection = XMLoadFloat4x4(game->Get_Transform_Float4x4(CPipeLine::D3DTS_PROJ));
    auto draw = ImGui::GetWindowDrawList();
    const auto origin = m_PreviewOrigin;
    draw->PushClipRect(origin, ImVec2(origin.x + m_PreviewSize.x, origin.y + m_PreviewSize.y), true);
    for (int i = -10; i <= 10; ++i)
    {
        for (int axis = 0; axis < 2; ++axis)
        {
            const auto start = axis == 0 ? XMVectorSet(static_cast<float>(i), 0, -5, 1) : XMVectorSet(-10, 0, static_cast<float>(i), 1);
            const auto end = axis == 0 ? XMVectorSet(static_cast<float>(i), 0, 15, 1) : XMVectorSet(10, 0, static_cast<float>(i), 1);
            if (XMVectorGetZ(XMVector3TransformCoord(start, view)) <= 0.1f || XMVectorGetZ(XMVector3TransformCoord(end, view)) <= 0.1f)
                continue;
            _float3 a, b;
            XMStoreFloat3(&a, XMVector3Project(start, 0, 0, m_PreviewSize.x, m_PreviewSize.y, 0, 1, projection, view, XMMatrixIdentity()));
            XMStoreFloat3(&b, XMVector3Project(end, 0, 0, m_PreviewSize.x, m_PreviewSize.y, 0, 1, projection, view, XMMatrixIdentity()));
            const ImU32 color = i == 0 ? (axis == 0 ? IM_COL32(64, 110, 106, 130) : IM_COL32(130, 74, 81, 130)) : IM_COL32(80, 96, 115, 65);
            draw->AddLine(ImVec2(origin.x + a.x, origin.y + a.y), ImVec2(origin.x + b.x, origin.y + b.y), color);
        }
    }
    draw->PopClipRect();
}
