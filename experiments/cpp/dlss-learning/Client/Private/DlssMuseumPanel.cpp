#include "DlssMuseumPanel.h"
#include "ApplicationContext.h"
#include "DebugUiManager.h"
#include "Renderer.h"
#include "define_render.h"

#include <imgui.h>
#include <shellapi.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Client
{
using namespace std;
using namespace Engine;

void DlssMuseumPanel::initialize(const filesystem::path& directory)
{
    m_directory = directory; m_exercise.initialize(directory); load_progress();
    m_code_font = ImGui::GetIO().Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\consola.ttf", 17.0f);
    m_title_font = ImGui::GetIO().Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\malgun.ttf", 56.0f);
}

void DlssMuseumPanel::begin_exhibit()
{
    select_lesson(0);
    m_village_mode = false;
    m_screen = Screen::Exhibit;
}

void DlssMuseumPanel::return_to_title()
{
    m_playing = false;
    m_screen = Screen::Title;
}

bool DlssMuseumPanel::set_verification_case(unsigned int index)
{
    if(index==0) return m_screen==Screen::Title && Village::VillageScene::verify_paths();
    if(index==1) {m_screen=Screen::Guide;return true;}
    if(index>=2 && index<58) {m_screen=Screen::Exhibit;select_lesson((index-2)/4);m_step=(index-2)%4;return true;}
    if(index>=58 && index<70) {m_screen=Screen::Exhibit;select_lesson(5);m_village_mode=true;m_village_settings.camera=(index-58)/4;m_village_settings.resolution=(index-58)%3;m_village_settings.diagnostic=1+(index%3);m_village_settings.reproject=index%2==0;m_village_settings.reject_depth=index%3!=0;return true;}
    if (index == 70) { select_lesson(3); m_focus_mode = 2; m_jitter_playing = false; return true; }
    if (index == 71 || index == 72)
    {
        if (m_jitter_frames != 1) return false; // Paused comparison must not keep accumulating.
        m_village_settings.resolution = index - 70;
        m_village.reset_history(); m_jitter_frames = 0;
        return true;
    }
    if (index == 73)
    {
        if (m_jitter_frames != 1) return false;
        m_large_village = true; m_village_view = 3; m_village_settings.diagnostic = 1;
        select_lesson(3);
        return m_village_mode && !m_large_village && m_village_settings.jitter_comparison;
    }
    if (index == 74)
    {
        select_lesson(7);
        return m_village_view == 3 && m_village_settings.diagnostic == 3 && !m_large_village;
    }
    if(index==75) {return_to_title();return !in_exhibit();}
    if(index==76) {m_screen=Screen::Exhibit;select_lesson(2);m_village_mode=false;m_exercise_room=0;const auto code=m_exercise.load_code(0);strncpy_s(m_code.data(),m_code.size(),code.c_str(),_TRUNCATE);m_open_exercise=true;return true;}
    return false;
}
void DlssMuseumPanel::render_title()
{
    const auto* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    ImGui::Begin("DLSS Museum Title", nullptr, ImGuiWindowFlags_NoDecoration
        | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings
        | ImGuiWindowFlags_NoBringToFrontOnFocus);
    const auto origin = ImGui::GetWindowPos();
    const auto size = ImGui::GetWindowSize();
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilledMultiColor(origin, {origin.x + size.x, origin.y + size.y},
        IM_COL32(9, 19, 28, 255), IM_COL32(13, 35, 43, 255),
        IM_COL32(5, 16, 24, 255), IM_COL32(6, 11, 20, 255));
    // 외부 이미지 대신 샘플 격자를 그려 전시의 주제를 타이틀에도 연결한다.
    const float cell = clamp(size.y / 22, 14.0f, 36.0f);
    const float time = static_cast<float>(ImGui::GetTime());
    for (int y = 0; y < 15; ++y)
        for (int x = 0; x < 18; ++x)
        {
            const float phase = sin(x * 0.35f + y * 0.22f + time * 0.35f);
            const int alpha = static_cast<int>(12 + (phase + 1) * 17);
            const ImVec2 point{origin.x + size.x * 0.58f + x * cell,
                origin.y + size.y * 0.17f + y * cell};
            draw->AddRectFilled(point, {point.x + cell - 3, point.y + cell - 3},
                IM_COL32(74, 201, 183, alpha), 2);
        }
    draw->AddLine({origin.x + size.x * 0.08f, origin.y + size.y * 0.09f},
        {origin.x + size.x * 0.92f, origin.y + size.y * 0.09f}, IM_COL32(65, 130, 137, 90));

    const float left = min(100.0f, size.x * 0.08f);
    const float top = size.y > 520 ? size.y * 0.22f : 24.0f;
    const float width = max(100.0f, min(480.0f, size.x - left * 2));
    ImGui::SetCursorPos({left, top});
    ImGui::PushStyleColor(ImGuiCol_ChildBg, {0, 0, 0, 0});
    ImGui::BeginChild("Title menu", {width, max(80.0f, size.y - top - 24)}, false);
    ImGui::TextColored({0.35f, 0.82f, 0.73f, 1}, "INTERACTIVE GRAPHICS MUSEUM");
    ImGui::Dummy({0, 14});
    const float title_size = clamp(width / 8.5f, 24.0f, 56.0f);
    const auto title_pos = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddText(m_title_font ? m_title_font : ImGui::GetFont(), title_size, title_pos,
        IM_COL32(231, 243, 245, 255), "DLSS MUSEUM");
    ImGui::Dummy({0, title_size + 12});
    ImGui::TextUnformatted("픽셀에서 시작하는 그래픽스 여행");
    ImGui::Dummy({0, 18});
    if (m_screen == Screen::Guide)
    {
        ImGui::TextWrapped("관람 안내");
        ImGui::Separator();
        ImGui::TextWrapped("14개 강의를 원리, 숫자 예시, 직접 관찰, 정리 순서로 따라갑니다. '함께 보기'로 설명과 장면을 나란히 보고, '강의 집중'과 '장면 집중'으로 하나씩 크게 볼 수 있습니다.");
        ImGui::TextWrapped("단순 도형으로 시작하고 마을 실습에서 움직이는 주민과 카메라를 관찰하세요. 코드 실습 버튼은 별도 편집 팝업을 엽니다. API나 AI 연결은 없습니다.");
        ImGui::TextWrapped("전시 안의 '타이틀로 돌아가기'는 재생을 멈춥니다. 다시 시작하면 첫 전시의 기본 조건으로 돌아갑니다.");
        ImGui::Dummy({0, 16});
        if (ImGui::Button("타이틀로 돌아가기", {width - 20, 44})) return_to_title();
    }
    else
    {
        ImGui::TextWrapped("작은 픽셀을 확대하고, 지난 화면을 겹치고, 움직임을 따라가며 DLSS 입력의 의미를 살펴보세요.");
        ImGui::Dummy({0, 26});
        ImGui::PushStyleColor(ImGuiCol_Button, {0.13f, 0.39f, 0.37f, 1});
        if (ImGui::Button("처음부터 학습", {width - 20, 48})) begin_exhibit();
        if (ImGui::Button("이어서 학습", {width - 20, 42})) { m_screen = Screen::Exhibit; }
        ImGui::PopStyleColor();
        ImGui::Dummy({0, 6});
        if (ImGui::Button("관람 안내", {width - 20, 42})) m_screen = Screen::Guide;
        ImGui::Dummy({0, 6});
        if (ImGui::Button("종료", {width - 20, 42})) m_exit_requested = true;
    }
    ImGui::Dummy({0, 22});
    ImGui::TextDisabled("%s", RenderConfig::version);
    ImGui::TextWrapped("원리 설명용 전시 / 실제 DLSS 실행 없음");
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::End();
    ImGui::PopStyleVar();
}

void DlssMuseumPanel::reset()
{
    m_settings = {};
    m_settings.jitter = m_room != 0;
    m_resolution = 1;
    m_playing = false;
    m_zoom = 1;
    m_lesson_changed = true;
}

void DlssMuseumPanel::render_image(ApplicationContext& context, MuseumSimulation::View view, const char* title)
{
    ImGui::TextUnformatted(title);
    const float width = max(16.0f, min(ImGui::GetContentRegionAvail().x,
        max(60.0f, ImGui::GetContentRegionAvail().y - 60) * 16 / 9));
    const ImVec2 size{width, width * 9 / 16};
    auto* texture = context.renderer().museum_srv(static_cast<unsigned int>(view));
    if (!texture)
    {
        ImGui::TextWrapped("이미지를 준비하지 못했습니다. 로그를 확인하세요.");
        return;
    }
    const float edge = (1 - 1 / m_zoom) * 0.5f;
    const auto origin = ImGui::GetCursorScreenPos();
    // 표시 단계에서 ImGui 기본 선형 필터가 최근접 비교를 다시 흐리지 않게 한다.
    auto* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddCallback([](const ImDrawList*, const ImDrawCmd* command)
    {
        auto* renderer = static_cast<Renderer*>(command->UserCallbackData);
        auto* sampler = renderer->museum_sampler();
        renderer->device_context()->PSSetSamplers(0, 1, &sampler);
    }, &context.renderer());
    ImGui::Image(static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(texture)), size,
        {edge, edge}, {1 - edge, 1 - edge});
    draw_list->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
    if (m_room == 2 && m_show_vectors && view == MuseumSimulation::View::Temporal)
    {
        auto* draw = ImGui::GetWindowDrawList();
        for (int row = 1; row < 4; ++row)
            for (int col = 1; col < 5; ++col)
            {
                const ImVec2 start{origin.x + size.x * col / 5, origin.y + size.y * row / 4};
                const ImVec2 end{start.x - m_settings.movement * size.x * m_zoom / 128, start.y};
                draw->AddLine(start, end, IM_COL32(80, 220, 180, 255), 2);
                if (abs(m_settings.movement) > 0.01f)
                {
                    const float direction = m_settings.movement > 0 ? 1.0f : -1.0f;
                    draw->AddTriangleFilled(end, {end.x + direction * 5, end.y - 3},
                        {end.x + direction * 5, end.y + 3}, IM_COL32(80, 220, 180, 255));
                }
            }
    }
}


}
