#include "Ui.h"
#include <algorithm>
#include <cstring>
#include <string>
namespace Lab::Ui
{
using namespace ImGui;
using namespace std;
void apply_theme(float scale)
{
    StyleColorsDark();
    auto &s = GetStyle();
    for (auto &color : s.Colors)
        color = ImVec4(.25f, .27f, .30f, 1);
    s.Colors[ImGuiCol_Text] = text;
    s.Colors[ImGuiCol_TextDisabled] = muted;
    s.Colors[ImGuiCol_WindowBg] = ImVec4(24 / 255.f, 26 / 255.f, 31 / 255.f, 1);
    s.Colors[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
    s.Colors[ImGuiCol_PopupBg] = ImVec4(34 / 255.f, 37 / 255.f, 43 / 255.f, 1);
    s.Colors[ImGuiCol_Border] = ImVec4(.27f, .29f, .33f, 1);
    s.Colors[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
    for (const auto id :
         {ImGuiCol_Button, ImGuiCol_FrameBg, ImGuiCol_Header, ImGuiCol_Tab})
        s.Colors[id] = ImVec4(.17f, .18f, .21f, 1);
    for (const auto id : {ImGuiCol_ButtonHovered, ImGuiCol_FrameBgHovered,
                          ImGuiCol_HeaderHovered, ImGuiCol_TabHovered})
        s.Colors[id] = ImVec4(.24f, .27f, .28f, 1);
    for (const auto id : {ImGuiCol_ButtonActive, ImGuiCol_FrameBgActive,
                          ImGuiCol_HeaderActive, ImGuiCol_TabSelected})
        s.Colors[id] = ImVec4(.18f, .29f, .27f, 1);
    for (const auto id :
         {ImGuiCol_CheckMark, ImGuiCol_SliderGrab, ImGuiCol_SliderGrabActive,
          ImGuiCol_NavCursor, ImGuiCol_TabSelectedOverline, ImGuiCol_PlotLines})
        s.Colors[id] = accent;
    s.Colors[ImGuiCol_TitleBg] = ImVec4(.12f, .13f, .15f, 1);
    s.Colors[ImGuiCol_TitleBgActive] = ImVec4(.16f, .18f, .20f, 1);
    s.Colors[ImGuiCol_TableHeaderBg] = ImVec4(.16f, .17f, .20f, 1);
    s.Colors[ImGuiCol_TableRowBg] = ImVec4(0, 0, 0, 0);
    s.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(1, 1, 1, .025f);
    s.Colors[ImGuiCol_ScrollbarBg] = ImVec4(.09f, .10f, .12f, 1);
    s.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(.33f, .35f, .39f, 1);
    s.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(.43f, .46f, .50f, 1);
    s.Colors[ImGuiCol_ScrollbarGrabActive] = accent;
    s.Colors[ImGuiCol_TextSelectedBg] = ImVec4(.30f, .50f, .45f, .55f);
    s.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, .60f);
    s.Colors[ImGuiCol_PlotHistogram] = difference;
    s.WindowPadding = ImVec2(22, 18);
    s.FramePadding = ImVec2(10, 5);
    s.ItemSpacing = ImVec2(8, 7);
    s.CellPadding = ImVec2(10, 5);
    s.FrameRounding = 3;
    s.FrameBorderSize = 1;
    s.PopupRounding = 5;
    s.WindowRounding = 0;
    s.TabRounding = 3;
    s.TabBarOverlineSize = 2;
    s.ScaleAllSizes(scale);
}
void begin(const char *title, const char *subtitle)
{
    const auto *v = GetMainViewport();
    SetNextWindowPos(v->WorkPos);
    SetNextWindowSize(v->WorkSize);
    Begin(title, nullptr,
          ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
              ImGuiWindowFlags_NoSavedSettings);
    TextColored(accent, "%s", title);
    TextWrapped("%s", subtitle);
    Separator();
    Spacing();
}
void end()
{
    End();
}
bool modal_open()
{
    return IsPopupOpen(nullptr,
                       ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
}
bool help(const char *label, const char *title, const char *body)
{
    const bool clicked = Button(label);
    if (clicked)
        OpenPopup(title);
    const float width = min(740.f, GetIO().DisplaySize.x - 40);
    SetNextWindowSize(ImVec2(width, 0), ImGuiCond_Appearing);
    SetNextWindowSizeConstraints(
        ImVec2(0, 0), ImVec2(GetIO().DisplaySize.x - 24, GetIO().DisplaySize.y - 24));
    bool open = true;
    if (BeginPopupModal(title, &open, ImGuiWindowFlags_AlwaysAutoResize))
    {
        PushTextWrapPos(GetCursorPosX() + width - 48);
        TextUnformatted(body);
        PopTextWrapPos();
        Spacing();
        if (Button("닫기", ImVec2(110, 0)) || IsKeyPressed(ImGuiKey_Escape))
            CloseCurrentPopup();
        EndPopup();
    }
    return clicked;
}
void code_compare(span<const CodeSnippet> snippets)
{
    if (snippets.empty())
        return;
    static int selected[2]{0, 1};
    static bool synchronized = true;
    static float scroll = 0;
    for (auto &value : selected)
        value = clamp(value, 0, static_cast<int>(snippets.size()) - 1);
    TextWrapped("실행에 사용한 원본 함수를 빌드 시 포함했습니다. 줄 번호는 원본 파일 "
                "기준입니다. 강조 줄은 비교할 핵심 연산입니다.");
    Checkbox("세로 스크롤 함께 이동", &synchronized);
    if (BeginTable("원본 코드", 2,
                   ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchSame |
                       ImGuiTableFlags_BordersInnerV))
    {
        for (int column = 0; column < 2; ++column)
        {
            TableNextColumn();
            PushID(column);
            SetNextItemWidth(-1);
            if (BeginCombo("##함수", snippets[selected[column]].title))
            {
                for (size_t i = 0; i < snippets.size(); ++i)
                    if (Selectable(snippets[i].title,
                                   selected[column] == static_cast<int>(i)))
                    {
                        selected[column] = static_cast<int>(i);
                        scroll = 0;
                    }
                EndCombo();
            }
            const auto &item = snippets[selected[column]];
            TextDisabled("%s : %d", item.file, item.first_line);
            if (SmallButton("코드 복사"))
                SetClipboardText(item.code);
            const float height = max(220.f, GetContentRegionAvail().y - 20);
            BeginChild("코드 본문", ImVec2(0, height), ImGuiChildFlags_Borders,
                       ImGuiWindowFlags_HorizontalScrollbar);
            if (synchronized && !IsWindowHovered())
                SetScrollY(scroll);
            if (GetIO().Fonts->Fonts.Size > 1) PushFont(GetIO().Fonts->Fonts[1]);
            const char *start = item.code;
            int line = item.first_line;
            while (*start)
            {
                const char *end = strchr(start, '\n');
                if (!end)
                    end = start + strlen(start);
                const string value(start, end);
                const bool focus =
                    item.focus[0] && value.find(item.focus) != string::npos;
                if (focus)
                {
                    const ImVec2 p = GetCursorScreenPos();
                    GetWindowDrawList()->AddRectFilled(
                        p,
                        ImVec2(p.x + max(GetContentRegionAvail().x,
                                         CalcTextSize(value.c_str()).x + 60),
                               p.y + GetTextLineHeight()),
                        amber_fill);
                }
                TextColored(focus ? difference : muted, "%4d", line++);
                SameLine();
                TextUnformatted(start, end);
                start = *end ? end + 1 : end;
            }
            if (GetIO().Fonts->Fonts.Size > 1) PopFont();
            if (synchronized && IsWindowHovered())
                scroll = GetScrollY();
            EndChild();
            PopID();
        }
        EndTable();
    }
}
} // namespace Lab::Ui
