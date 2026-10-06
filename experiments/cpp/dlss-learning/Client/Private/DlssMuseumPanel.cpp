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

void DlssMuseumPanel::set_verification_case(unsigned int index)
{
    m_room = static_cast<int>(index / 4);
    reset();
    m_resolution = static_cast<int>(index % 3);
    m_settings.input_width = 16 << m_resolution;
    m_settings.movement = index % 2 ? 8.0f : -8.0f;
    m_settings.reproject = index % 2 == 0;
    m_settings.history_weight = index % 4 == 0 ? 0 : 0.5f;
    m_playing = m_room != 0;
    m_show_code = true;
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
    const float width = max(16.0f, ImGui::GetContentRegionAvail().x);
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

void DlssMuseumPanel::render_lesson()
{
    if (m_room == 0)
    {
        ImGui::TextWrapped("1. 작은 이미지를 그냥 늘리면 어떻게 될까요?");
        ImGui::Separator();
        ImGui::TextWrapped("왼쪽은 128 x 72에서 직접 샘플한 기준 영상입니다. 나머지는 같은 도형을 낮은 해상도에서 샘플한 뒤 확대했습니다.");
        ImGui::TextWrapped("최근접 보간은 가까운 픽셀 값을 그대로 선택합니다. 사각형 경계가 드러납니다. 쌍선형 보간은 주변 네 픽셀을 섞어 경계를 부드럽게 만듭니다.");
        ImGui::TextWrapped("입력을 16 x 9로 낮추고 얇은 줄을 보세요. 부드럽게 만드는 것만으로 놓친 줄의 위치를 정확하게 알 수는 없습니다.");
    }
    else if (m_room == 1)
    {
        ImGui::TextWrapped("2. 이전 프레임이 다른 위치를 샘플했다면?");
        ImGui::Separator();
        ImGui::TextWrapped("지터는 샘플 위치를 조금 옮기는 것입니다. 이 모형은 현재와 이전 프레임에 반대 방향의 0.25 입력 픽셀 오프셋을 적용합니다.");
        ImGui::TextWrapped("이전 영상의 좌표를 현재 장면에 맞춰 읽고 두 프레임을 섞습니다. 지터를 끄거나 이전 프레임 비중을 0으로 바꾸어 비교해 보세요.");
        ImGui::TextWrapped("두 장을 평균하는 교육용 예시입니다. 더 많은 프레임의 누적, 깊이 기반 가림 판정이나 AI 추론은 수행하지 않습니다. 항상 더 선명해지는 것도 아닙니다.");
    }
    else
    {
        ImGui::TextWrapped("3. 움직인 장면에서 같은 표면을 어떻게 찾을까요?");
        ImGui::Separator();
        ImGui::TextWrapped("장면 전체가 수평으로 이동합니다. 색상으로 물체를 찾지 않고, 이미 알고 있는 이동량으로 이전 좌표를 계산합니다.");
        ImGui::TextWrapped("현재 위치가 42, 이전 위치가 40이면 current -> previous 모션 벡터는 -2입니다. 초록 화살표도 이전 위치를 가리킵니다.");
        ImGui::TextWrapped("이동량을 8로 올리고 '이전 좌표로 재투영'을 꺼 보세요. 다른 위치의 도형을 섞어 잔상이 생깁니다. 다시 켜면 위치가 맞습니다.");
        ImGui::TextWrapped("실제 엔진은 물체와 카메라 변환으로 픽셀별 모션을 만듭니다. 이 예시는 전체 이동만 다루며, 화면 밖의 이력은 버립니다.");
    }
    ImGui::Separator();
    ImGui::Checkbox("코드 연결 보기", &m_show_code);
    if (m_show_code)
    {
        ImGui::TextWrapped("Engine/Private/MuseumSimulation.cpp");
        ImGui::TextWrapped("render_input: 낮은 해상도 샘플 생성\nsample: 최근접/쌍선형 보간\nupdate: 이전 좌표 계산과 두 프레임 혼합");
        ImGui::TextUnformatted("의사 코드:\nprevious_x = current_x - movement;\nresult = lerp(current, history, weight);");
        ImGui::TextWrapped("실제 SDK 작성 위치: Engine/Private/DlssManager.cpp\nquery_support / create_feature / evaluate / release_feature");
    }
    ImGui::Separator();
    ImGui::TextWrapped("이 전시의 도형 샘플, 보간과 혼합은 CPU에서 계산합니다. DX11 텍스처 업로드와 화면 표시는 GPU가 처리합니다.");
    ImGui::TextWrapped("DLSS Super Resolution은 저해상도 영상, 움직임 정보와 이전 프레임 정보를 활용합니다. 이 전시는 그 입력의 의미를 설명하는 모형이며 실제 DLSS 출력은 없습니다.");
    if (ImGui::Button("NVIDIA 공식 설명 열기"))
        ShellExecuteW(nullptr, L"open", L"https://developer.nvidia.com/rtx/dlss", nullptr, nullptr, SW_SHOWNORMAL);
}

bool DlssMuseumPanel::render(ApplicationContext& context)
{
    auto& ui = context.debug_ui_manager();
    ui.set_next_window_default_dock(DebugUiDockRegion::Controls);
    ImGui::Begin("전시 순서와 조작###Experiment Controls");
    ImGui::Text("DLSS 박물관 %s", RenderConfig::version);
    ImGui::TextWrapped("원리 설명용 모형 / 실제 DLSS 실행 없음");
    const char* rooms[] = {"1  픽셀 확대실", "2  이전 프레임실", "3  움직임과 잔상실"};
    for (int index = 0; index < 3; ++index)
        if (ImGui::Selectable(rooms[index], m_room == index)) { m_room = index; reset(); }
    ImGui::Separator();
    if (ImGui::Combo("입력 해상도", &m_resolution, "16 x 9\0 32 x 18\0 64 x 36\0"))
        m_settings.input_width = 16 << m_resolution;
    ImGui::SliderFloat("확대 관찰", &m_zoom, 1, 4, "%.1fx");
    ImGui::SliderFloat("장면 위치", &m_settings.position, -12, 12, "%.1f px");
    if (m_room != 0)
    {
        ImGui::Checkbox("재생 (초당 30단계 속도)", &m_playing);
        if (ImGui::Button("한 단계 이동"))
        {
            m_playing = false;
            m_settings.position += m_settings.movement;
            if (m_settings.position > 12 || m_settings.position < -12) m_settings.position = 0;
        }
        ImGui::SliderFloat("단계당 이동량", &m_settings.movement, -8, 8, "%.1f px");
        ImGui::SliderFloat("이전 프레임 비중", &m_settings.history_weight, 0, 1, "%.2f");
        ImGui::Checkbox("다른 위치 샘플 (지터)", &m_settings.jitter);
        ImGui::Checkbox("이전 좌표로 재투영", &m_settings.reproject);
        if (m_room == 2) ImGui::Checkbox("모션 벡터 표시", &m_show_vectors);
        ImGui::Text("current -> previous: (%.1f, 0) output px", -m_settings.movement);
    }
    if (ImGui::Button("전시 초기화")) reset();
    ImGui::End();

    // 두 장면을 독립 생성한다. 재생은 장면 위치만 변경하며 모형의 이력을 누적하지 않는다.
    if (m_playing)
    {
        m_settings.position += m_settings.movement * min(ImGui::GetIO().DeltaTime, 0.1f) * 30;
        if (m_settings.position > 12 || m_settings.position < -12) m_settings.position = 0;
    }
    m_simulation.update(m_settings);
    for (unsigned int index = 0; index < static_cast<unsigned int>(MuseumSimulation::View::Count); ++index)
    {
        const auto view = static_cast<MuseumSimulation::View>(index);
        const auto pixels = m_simulation.rgba(view);
        if (!context.renderer().upload_museum_image(index, pixels.data(), 128, 72))
            return false;
    }
    ui.set_next_window_default_dock(DebugUiDockRegion::Scene);
    ImGui::Begin("비교 전시###Scene View");
    ImGui::TextWrapped("같은 도형, 같은 현재 위치 / 표시 영상은 128 x 72 / 확대는 중앙 영역 관찰");
    if (ImGui::BeginTable("MuseumImages", 3, ImGuiTableFlags_SizingStretchSame))
    {
        ImGui::TableNextColumn();
        render_image(context, MuseumSimulation::View::Reference, "기준 / 높은 해상도 직접 샘플");
        ImGui::TableNextColumn();
        render_image(context, MuseumSimulation::View::Nearest, "최근접 확대 / 픽셀 복사");
        ImGui::TableNextColumn();
        render_image(context, MuseumSimulation::View::Bilinear, "쌍선형 확대 / 네 픽셀 혼합");
        if (m_room != 0)
        {
            ImGui::TableNextColumn();
            render_image(context, MuseumSimulation::View::Previous, "이전 프레임 / 정렬 전");
            ImGui::TableNextColumn();
            render_image(context, MuseumSimulation::View::Temporal, "두 프레임 혼합 / 교육용 모형");
        }
        ImGui::EndTable();
    }
    ImGui::End();
    ui.set_next_window_default_dock(DebugUiDockRegion::Performance);
    ImGui::Begin("강의와 코드###Live Performance");
    render_lesson();
    if (m_lesson_changed)
    {
        ImGui::SetScrollY(0);
        m_lesson_changed = false;
    }
    ImGui::End();
    return true;
}
}
