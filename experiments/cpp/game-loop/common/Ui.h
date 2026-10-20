#pragma once
#include "imgui.h"
#include <span>
namespace Lab
{
struct CodeSnippet
{
    const char *title;
    const char *file;
    int first_line;
    const char *code;
    const char *focus;
};
namespace Ui
{
inline constexpr ImVec4 text{0.902f, 0.910f, 0.922f, 1};
inline constexpr ImVec4 muted{0.659f, 0.678f, 0.718f, 1};
inline constexpr ImVec4 accent{0.412f, 0.773f, 0.710f, 1};
inline constexpr ImVec4 difference{0.890f, 0.702f, 0.353f, 1};
inline constexpr ImVec4 danger{0.843f, 0.478f, 0.510f, 1};
inline constexpr ImU32 panel = IM_COL32(34, 37, 43, 255);
inline constexpr ImU32 grid = IM_COL32(63, 67, 76, 255);
inline constexpr ImU32 amber_fill = IM_COL32(70, 55, 33, 255);
inline constexpr ImU32 teal_fill = IM_COL32(35, 67, 61, 255);
void apply_theme(float scale);
void begin(const char *title, const char *subtitle);
void end();
bool help(const char *label, const char *title, const char *body);
bool modal_open();
void code_compare(std::span<const CodeSnippet> snippets);
} // namespace Ui
} // namespace Lab
