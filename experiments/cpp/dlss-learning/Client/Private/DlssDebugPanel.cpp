#include "DlssDebugPanel.h"
#include "ApplicationContext.h"
#include "DebugUiManager.h"
#include "DlssManager.h"
#include "Renderer.h"
#include "define_render.h"

#include <imgui.h>
#include <algorithm>
#include <cstdint>

namespace Client
{
using namespace std;
using namespace Engine;

void DlssDebugPanel::render_target(const char* title, ID3D11ShaderResourceView* texture,
    unsigned int width, unsigned int height)
{
    ImGui::TextUnformatted(title);
    ImGui::TextDisabled("%u x %u | RGBA8", width, height);
    if (!texture)
    {
        ImGui::TextUnformatted("렌더타겟을 준비하지 못했습니다. 로그를 확인하세요.");
        return;
    }
    const auto space = ImGui::GetContentRegionAvail();
    const float image_width = max(1.0f, min(space.x, space.y * 16.0f / 9.0f));
    ImGui::Image(static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(texture)),
        {image_width, image_width * 9.0f / 16.0f});
}

void DlssDebugPanel::render(ApplicationContext& context)
{
    auto& ui = context.debug_ui_manager();
    auto& renderer = context.renderer();
    auto& dlss = context.dlss_manager();
    ui.set_next_window_default_dock(DebugUiDockRegion::Scene);
    ImGui::Begin("렌더타겟###Scene View");
    if (ImGui::BeginTable("Targets", 2, ImGuiTableFlags_SizingStretchSame))
    {
        ImGui::TableNextColumn();
        render_target("입력 / DX11 색상", renderer.input_srv(), RenderConfig::input_width, RenderConfig::input_height);
        ImGui::TableNextColumn();
        render_target("출력 / DLSS 재구성", renderer.output_srv(), RenderConfig::output_width, RenderConfig::output_height);
        ImGui::EndTable();
    }
    ImGui::End();

    ui.set_next_window_default_dock(DebugUiDockRegion::Controls);
    ImGui::Begin("DLSS 상태###Experiment Controls");
    ImGui::Text("DLSS %s", RenderConfig::version);
    ImGui::TextWrapped("%s", dlss.status());
    ImGui::Separator();
    ImGui::TextWrapped("%s", dlss.output_ready() ? "DLSS 출력 준비 완료" : "DLSS 출력 없음");
    ImGui::TextWrapped("입력 렌더링 -> DLSS 처리 -> ImGui 표시");
    ImGui::End();
}
}
