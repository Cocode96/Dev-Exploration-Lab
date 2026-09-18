#pragma once
#include "Client_Defines.h"
#include "imgui.h"

BEGIN(Client)
class CEffect_Tool;
class CEffectToolLayout final
{
public:
    void Initialize();
    void Begin_Frame(CEffect_Tool& tool);
    void Render_Preview();
    bool Is_PreviewHovered() const { return m_bPreviewHovered; }
private:
    void Reset_Layout(ImGuiID dockSpace);
    void Draw_Grid();
private:
    ImVec2 m_PreviewOrigin;
    ImVec2 m_PreviewSize;
    bool m_bPreviewHovered = false;
    bool m_bResetLayout = false;
    bool m_bShowGrid = true;
    bool m_bCheckedLayout = false;
};
END
