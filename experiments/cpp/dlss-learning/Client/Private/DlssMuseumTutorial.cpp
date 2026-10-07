#include "DlssMuseumPanel.h"
#include "ApplicationContext.h"
#include "Renderer.h"
#include "define_render.h"
#include <imgui.h>
#include <shellapi.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <cstring>
#include <sstream>
#include <cstdio>

namespace Client
{
using namespace std;
using namespace Engine;

void DlssMuseumPanel::save_progress()
{
    const auto destination = m_exercise.draft_directory().parent_path() / "tutorial-v1.txt";
    const auto temporary = filesystem::path(destination.wstring() + L".tmp");
    ofstream output(temporary);
    output << "DLSS_TUTORIAL_1\n" << m_lesson << ' ' << m_step << '\n';
    for (auto progress : m_progress)
        output << progress << ' ';
    output << '\n';
    for (bool pass : m_exercise_passed)
        output << pass << ' ';
    output.close();
    if (!output ||
        !MoveFileExW(temporary.c_str(), destination.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        m_save_status = "진행 저장 실패: 사용자 폴더의 쓰기 권한을 확인하세요.";
    else
        m_save_status = "진행 저장됨";
}

void DlssMuseumPanel::load_progress()
{
    ifstream input(m_exercise.draft_directory().parent_path() / "tutorial-v1.txt");
    string version;
    int lesson{}, step{};
    array<unsigned int, 14> progress{};
    array<bool, 3> passed{};
    if (!(input >> version >> lesson >> step) || version != "DLSS_TUTORIAL_1" || lesson < 0 || lesson >= 14 ||
        step < 0 || step > 3)
        return;
    for (auto &value : progress)
        if (!(input >> value) || value > 15)
            return;
    for (auto &value : passed)
        if (!(input >> value))
            return;
    select_lesson(lesson);
    m_step = step;
    m_progress = progress;
    m_exercise_passed = passed;
}

void DlssMuseumPanel::select_lesson(int index)
{
    m_lesson = clamp(index, 0, 13);
    m_step = 0;
    m_room = MuseumCourse::lessons[m_lesson].room;
    reset();
    m_shape_view = m_lesson < 2 ? 1 : m_lesson <= 5 && m_lesson >= 3 ? 4 : 2;
    m_village_settings = {};
    m_large_village = false;
    m_village_view = m_lesson >= 5 && m_lesson <= 7 ? 3 : m_lesson < 3 ? 1 : 2;
    m_village_mode = m_lesson == 3 || m_lesson >= 5;
    m_jitter_zoom = 2;
    m_jitter_center_x = .45f;
    m_jitter_center_y = .6f;
    m_jitter_playing = true;
    m_jitter_frames = 0;
    m_jitter_clock = 0;
    m_jitter_analysis = {};
    if (m_lesson == 3)
    {
        m_settings.movement = 0;
        m_village_settings.camera_paused = m_village_settings.residents_paused = true;
        m_village_settings.jitter_comparison = true;
        m_village_settings.resolution = 0;
    }
    if (m_lesson == 6) m_settings.movement = 8;
    if (m_lesson == 4) m_settings.jitter = false;
    if (m_lesson == 4 || m_lesson == 11)
    {
        m_settings.movement = 8;
        m_settings.reproject = false;
    }
    m_village_settings.camera = m_lesson == 3 || m_lesson == 7 ? 2 : m_lesson >= 4 ? 1 : 0;
    if (m_lesson == 4)
    {
        m_village_settings.jitter = false;
        m_village_settings.reproject = false;
        m_village_settings.history_weight = .5f;
    }
    m_village_settings.diagnostic = m_lesson == 5 ? 2 : m_lesson == 7 ? 3 : 1;
    m_village.reset_history();
}

void DlssMuseumPanel::render_lesson()
{
    const auto &lesson = MuseumCourse::lessons[m_lesson];
    ImGui::TextColored({.4f, .85f, .76f, 1}, "%s", lesson.title);
    const char *steps[]{"1 장면과 원리", "2 숫자로 따라가기", "3 조작과 관찰", "4 연결해서 이해하기"};
    ImGui::Text("%s", steps[m_step]);
    ImGui::Separator();
    ImGui::Spacing();
    const char *content[]{lesson.principle, lesson.example, lesson.observation, lesson.takeaway};
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + min(800.0f, ImGui::GetContentRegionAvail().x));
    ImGui::TextUnformatted(content[m_step]);
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
    ImGui::Separator();
    if (m_step == 2)
    {
        if (m_lesson == 6)
            ImGui::TextWrapped("출력 이동 %.1f px / UV %.5f / 입력 이동 %.2f px", m_settings.movement,
                               m_settings.movement / 128, m_settings.movement * m_settings.input_width / 128);
        if (m_lesson == 7)
        {
            ImGui::Checkbox("앞 물체가 비켜남", &m_disoccluded);
            ImGui::TextWrapped("이전 표면: 2m / 현재 표면: %dm\n%s", m_disoccluded ? 10 : 2,
                               m_disoccluded ? "서로 다른 표면 -> 이력 거부"
                                             : "같은 거리 -> 이력 후보 (거리만으로 확정하지 않음)");
        }
        if (m_lesson == 11)
        {
            ImGui::SliderFloat("CPU 비용 ms", &m_cpu_ms, 2, 30);
            ImGui::SliderFloat("GPU 합계 ms", &m_gpu_ms, 2, 30);
            ImGui::TextWrapped("병렬 실행을 단순화한 처리율 상한: 약 %.0f FPS\n실측이 아닌 비용 모형",
                               1000 / max(m_cpu_ms, m_gpu_ms));
        }

    }
    if (lesson.exercise >= 0)
    {
        ImGui::TextWrapped("실습: %s",
                           m_exercise_passed[lesson.exercise] ? "수치 검사 통과 기록 있음" : "직접 작성할 C++ 함수");
        if (ImGui::Button("코드 실습 열기", {-1, 36}))
        {
            m_exercise_room = lesson.exercise;
            m_code.fill(0);
            const auto code = m_exercise.load_code(m_exercise_room);
            strncpy_s(m_code.data(), m_code.size(), code.c_str(), _TRUNCATE);
            m_open_exercise = true;
            m_hint = false;
            m_playing = false;
        }
    }
    if (m_step == 3 && m_lesson == 13)
        ImGui::TextWrapped("여기까지 강의 경로를 둘러봤습니다. 진행 완료는 열람 기록이며 이해도 자동 판정은 아닙니다.");
}

void DlssMuseumPanel::render_exercise(ApplicationContext &context)
{
    const bool was_running = m_exercise.running();
    m_exercise.poll();
    if (was_running && m_exercise.finished())
    {
        m_select_exercise_report = true;
        m_exercise_passed[m_exercise.room()] = m_exercise.passed();
        save_progress();
    }
    if (m_open_exercise)
    {
        ImGui::OpenPopup("C++ 코드 실습");
        m_open_exercise = false;
    }
    const auto *viewport = ImGui::GetMainViewport();
    const auto size = viewport->WorkSize;
    ImGui::SetNextWindowPos({viewport->WorkPos.x + size.x * .5f, viewport->WorkPos.y + size.y * .5f},
                             ImGuiCond_Always, {.5f, .5f});
    ImGui::SetNextWindowSize({min(size.x - 24, 1600.0f), max(200.0f, size.y - 24)}, ImGuiCond_Always);
    if (!ImGui::BeginPopupModal("C++ 코드 실습", nullptr,
                               ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize))
        return;
    const char *names[]{"bilinear(a, b, c, d, tx, ty)", "blend_history(current, history, weight)",
                        "previous_x(current_x, movement)"};
    ImGui::TextUnformatted(names[m_exercise_room]);
    ImGui::BeginDisabled(m_exercise.running());
    if (ImGui::Button("저장 후 컴파일 / 검사", {210, 32}))
    {
        m_exercise_snapshot = m_simulation;
        m_executed_code = m_code.data();
        m_executed_room = m_exercise_room;
        if (!m_exercise.start(m_exercise_room, m_executed_code, m_exercise_snapshot.exercise_inputs(m_exercise_room)))
            m_select_exercise_report = true;
        save_progress();
    }
    ImGui::SameLine();
    if (ImGui::Button("힌트", {60, 32})) m_hint = !m_hint;
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("저장하고 닫기", {140, 32}))
    {
        if (m_exercise.save_code(m_exercise_room, m_code.data()))
        {
            save_progress();
            ImGui::CloseCurrentPopup();
        }
    }
    if (m_exercise.running())
    {
        ImGui::SameLine();
        if (ImGui::Button("검사 중단", {100, 32}))
        {
            m_exercise.cancel();
            m_select_exercise_report = true;
        }
    }
    ImGui::Separator();
    // Both panes remain independently scrollable; on smaller windows they stack.
    const bool wide = ImGui::GetContentRegionAvail().x >= 900;
    const float body_height = ImGui::GetContentRegionAvail().y;
    const float editor_width = wide ? ImGui::GetContentRegionAvail().x * .40f : 0;
    ImGui::BeginChild("Exercise editor", {editor_width, wide ? 0 : max(150.0f, body_height * .4f)}, true);
    ImGui::TextUnformatted("내 코드");
    ImGui::SameLine();
    ImGui::TextDisabled("Tab 들여쓰기 / Ctrl+Z 되돌리기");
    if (m_hint)
    {
        const char *hints[]{
            "가로 보간 두 번, 세로 보간 한 번으로 나누세요. 한 축의 보간은 시작값*(1-t)+끝값*t입니다. a/b는 위쪽, c/d는 아래쪽입니다.",
            "weight는 이전 값의 비중입니다. 현재 값의 비중과 합하면 1이어야 합니다. weight=0과 1부터 검사하세요.",
            "movement는 이전 -> 현재 이동량입니다. 현재가 42이고 오른쪽으로 2 이동했다면 이전은 40입니다. 왼쪽 이동도 같은 식으로 처리해야 합니다."};
        ImGui::TextWrapped("%s", hints[m_exercise_room]);
    }
    ImGui::BeginDisabled(m_exercise.running());
    if (m_code_font) ImGui::PushFont(m_code_font);
    const bool changed = ImGui::InputTextMultiline("##code", m_code.data(), m_code.size(),
        {-1, max(80.0f, ImGui::GetContentRegionAvail().y - 58)}, ImGuiInputTextFlags_AllowTabInput);
    if (m_code_font) ImGui::PopFont();
    ImGui::EndDisabled();
    if (changed) m_exercise_passed[m_exercise_room] = false;
    ImGui::TextWrapped("빈 return에 직접 수식을 작성하세요. 저장/닫기는 초안을 보존합니다. 컴파일에는 Visual Studio C++ v145 도구가 필요하며 작성한 C++는 사용자 권한으로 실행됩니다.");
    ImGui::EndChild();
    if (wide) ImGui::SameLine();
    ImGui::BeginChild("Exercise results", {0, 0}, true);
    render_exercise_results(context);
    ImGui::EndChild();
    ImGui::EndPopup();
}

void DlssMuseumPanel::render_exercise_results(ApplicationContext &context)
{
    const bool same_room = m_executed_room == m_exercise_room;
    const bool has_output = same_room && m_exercise.output().size() == 128 * 72;
    const bool stale = same_room && m_executed_code != m_code.data();
    const auto &snapshot = same_room ? m_exercise_snapshot : m_simulation;
    const auto &inputs = snapshot.exercise_inputs(m_exercise_room);
    ImGui::TextUnformatted("기대 결과와 실제 결과");
    const char *status = !same_room ? "아직 실행하지 않았습니다. 코드를 작성한 뒤 검사하세요."
        : m_exercise.running() ? "컴파일 / 검사 중..."
        : stale ? "코드가 바뀌었습니다. 아래는 이전 실행 결과입니다. 다시 검사하세요."
        : m_exercise.passed() ? "수치 검사 통과"
        : has_output ? "수치 검사 실패: 아래 표의 실패 항목을 확인하세요."
        : "실제 결과 없음: 컴파일 로그에서 오류 또는 중단 원인을 확인하세요.";
    ImGui::PushTextWrapPos();
    ImGui::TextColored(same_room && m_exercise.passed() && !stale ? ImVec4(.4f, .9f, .5f, 1)
        : ImVec4(1, .78f, .4f, 1), "%s", status);
    ImGui::PopTextWrapPos();
    ImGui::TextWrapped("기대 = 기준 수식의 출력 / 실제 = 내 코드의 출력. 두 영상은 같은 도형 입력과 설정을 사용합니다.");
    if (m_exercise_room == 2)
        ImGui::TextWrapped("반환값은 이전 x 좌표입니다. 그 좌표에서 이전 영상을 읽어 도형으로 표시합니다.");
    ImGui::Checkbox("차이 영상 보기", &m_exercise_difference);
    if (inputs.size() == 128 * 72)
    {
        array<vector<uint32_t>, 3> pixels;
        for (auto &image : pixels) image.resize(inputs.size());
        float maximum_error = 0;
        double total_error = 0;
        for (size_t i = 0; i < inputs.size(); ++i)
        {
            const auto &a = inputs[i];
            const float expected = m_exercise_room == 0 ? lerp(lerp(a[0], a[1], a[4]), lerp(a[2], a[3], a[4]), a[5])
                : m_exercise_room == 1 ? lerp(a[0], a[1], a[2]) : a[0] - a[1];
            const float actual = has_output ? m_exercise.output()[i] : expected;
            const auto display_value = [&](float value) {
                return m_exercise_room == 2 ? MuseumSimulation::sample(snapshot.image(MuseumSimulation::View::Previous),
                    clamp(value, -1024.0f, 1024.0f), float(i / 128), true) : value;
            };
            const auto gray = [](float value) {
                const auto channel = static_cast<uint32_t>(round(clamp(value, 0.0f, 1.0f) * 255));
                return 0xff000000u | (channel << 16) | (channel << 8) | channel;
            };
            const float expected_color = display_value(expected), actual_color = display_value(actual);
            pixels[0][i] = gray(expected_color);
            pixels[1][i] = gray(actual_color);
            pixels[2][i] = gray(abs(clamp(expected_color, 0.0f, 1.0f) - clamp(actual_color, 0.0f, 1.0f)));
            const float error = abs(expected - actual);
            total_error += error;
            maximum_error = max(maximum_error, error);
        }
        const float image_width = max(16.0f, min(320.0f, (ImGui::GetContentRegionAvail().x - 16) * .5f));
        if (ImGui::BeginTable("Exercise images", 2, ImGuiTableFlags_SizingStretchSame))
        {
            for (int i = 0; i < 2; ++i)
            {
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(i == 0 ? "기대 도형" : "실제 도형 / 내 코드");
                if ((i == 0 || has_output) && context.renderer().upload_museum_image(5 + i, pixels[i].data(), 128, 72))
                    ImGui::Image(static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(context.renderer().museum_srv(5 + i))),
                        {image_width, image_width * 9 / 16});
                else
                {
                    ImGui::BeginChild("No exercise output", {image_width, image_width * 9 / 16}, true);
                    ImGui::TextWrapped("%s", m_exercise.running() ? "검사 중..." : "실행 결과가 없습니다.");
                    ImGui::EndChild();
                }
            }
            ImGui::EndTable();
        }
        if (has_output)
        {
            ImGui::TextWrapped("도형 입력 전체의 반환값 오차: 평균 %.6g / 최대 %.6g%s", total_error / inputs.size(),
                maximum_error, m_exercise_room == 2 ? " px" : "");
            if (m_exercise_difference && context.renderer().upload_museum_image(7, pixels[2].data(), 128, 72))
            {
                ImGui::TextWrapped("영상 밝기의 절대 차이 / 검정=같음, 밝을수록 다름 (범위 0~1)");
                ImGui::Image(static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(context.renderer().museum_srv(7))),
                    {image_width, image_width * 9 / 16});
            }
        }
    }
    ImGui::TextWrapped("실행 당시의 도형 비교이며 마을 GPU 셰이더에는 적용하지 않습니다.");
    ImGui::Separator();
    ImGui::BeginChild("Exercise report content", {0, max(150.0f, ImGui::GetContentRegionAvail().y)});
    if (ImGui::BeginTabBar("Exercise report tabs"))
    {
        if (ImGui::BeginTabItem("수치 검사", nullptr,
            m_select_exercise_report && has_output ? ImGuiTabItemFlags_SetSelected : 0))
        {
            const char *arguments[]{"입력 순서: a, b, c, d, tx, ty", "입력 순서: current, history, weight",
                "입력 순서: current_x, movement"};
            ImGui::TextWrapped("%s / 허용 오차 < 0.00001", arguments[m_exercise_room]);
            int count = 0, passed = 0;
            if (ImGui::BeginTable("Exercise cases", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg
                | ImGuiTableFlags_SizingStretchProp))
            {
                ImGui::TableSetupColumn("판정", ImGuiTableColumnFlags_WidthFixed, 48);
                ImGui::TableSetupColumn("입력", ImGuiTableColumnFlags_WidthStretch, 2.3f);
                ImGui::TableSetupColumn("기대값");
                ImGui::TableSetupColumn("실제값");
                ImGui::TableSetupColumn("절대 오차");
                ImGui::TableHeadersRow();
                istringstream report(same_room && !m_exercise.running() ? m_exercise.report() : string{});
                string line;
                while (getline(report, line))
                {
                    const bool ok = line.starts_with("PASS case ");
                    if (!ok && !line.starts_with("FAIL case ")) continue;
                    const auto begin = line.find('['), end = line.find(']');
                    float expected{}, actual{};
                    if (begin == string::npos || end == string::npos || end <= begin
                        || sscanf_s(line.c_str() + end, "] expected %f, actual %f", &expected, &actual) != 2) continue;
                    istringstream arguments_stream(line.substr(begin + 1, end - begin - 1));
                    string value, input;
                    const int argument_count = m_exercise_room == 0 ? 6 : m_exercise_room == 1 ? 3 : 2;
                    for (int i = 0; i < argument_count && arguments_stream >> value; ++i)
                    {
                        float number{};
                        if (sscanf_s(value.c_str(), "%f", &number) != 1) break;
                        char formatted[32]{};
                        snprintf(formatted, sizeof(formatted), "%.6g", number);
                        input += (i ? ", " : "") + string(formatted);
                    }
                    ++count;
                    passed += ok;
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    ImGui::TextColored(ok ? ImVec4(.4f, .9f, .5f, 1) : ImVec4(1, .5f, .4f, 1), "%s", ok ? "통과" : "실패");
                    ImGui::TableNextColumn(); ImGui::TextWrapped("%s", input.c_str());
                    ImGui::TableNextColumn(); ImGui::Text("%.6g", expected);
                    ImGui::TableNextColumn(); ImGui::Text("%.6g", actual);
                    ImGui::TableNextColumn(); ImGui::Text("%.6g", abs(expected - actual));
                }
                ImGui::EndTable();
            }
            if (count) ImGui::Text("%d / %d 통과", passed, count);
            else ImGui::TextWrapped("검사가 완료되면 입력, 기대값, 실제값이 여기에 표시됩니다. 결과가 없으면 컴파일 로그를 확인하세요.");
            ImGui::EndTabItem();
        }
        const bool show_error = m_select_exercise_report && same_room && !m_exercise.running() && !has_output;
        if (ImGui::BeginTabItem("컴파일 로그", nullptr, show_error ? ImGuiTabItemFlags_SetSelected : 0))
        {
            if (ImGui::Button("로그 복사")) ImGui::SetClipboardText(same_room ? m_exercise.report().c_str() : "");
            ImGui::TextWrapped("%s", same_room ? m_exercise.report().c_str() : "아직 실행한 검사가 없습니다.");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
        m_select_exercise_report = false;
    }
    ImGui::EndChild();
}

void DlssMuseumPanel::render_motion_controls()
{
    ImGui::SetNextItemWidth(180);
    ImGui::SliderFloat("진한 색 기준 (px/프레임)", &m_village_settings.motion_range, .1f, 8, "%.2f");
    ImGui::Checkbox("지터까지 색으로 보기", &m_village_settings.motion_include_jitter);
    ImGui::TextWrapped("색=이전 위치 방향 / 회색=이동 없음. 기준을 낮추면 작은 이동도 진해집니다.");
    if (ImGui::CollapsingHeader("모션 색 읽는 법"))
    {
        ImGui::TextWrapped("출력 640 x 360 기준입니다. 1 px/프레임은 두 화면 사이의 1픽셀 이동입니다. "
                           "기준이 2이면 2픽셀 이상에서 가장 진한 색이 됩니다. 해상도나 이동 속도를 바꾸는 설정은 아닙니다.\n\n"
                           "현재 -> 이전 위치: 빨강=오른쪽, 연두=위, 청록=왼쪽, 보라=아래. "
                           "오른쪽으로 걷는 주민의 이전 위치는 왼쪽이므로 청록 계열로 보입니다.\n\n"
                           "지터를 포함하면 샘플 위치의 교대 이동도 색에 섞여 번갈아 번쩍일 수 있습니다. "
                           "기본 표시는 이 성분을 뺍니다. 시간 재구성에는 원래 벡터를 그대로 씁니다. "
                           "카메라가 움직이면 정지한 건물도 화면 안에서는 이동합니다.");
    }
}

void DlssMuseumPanel::render_village(ApplicationContext &context)
{
    if (!m_village_attempted)
    {
        m_village_attempted = true;
        m_village.initialize(context.renderer().device(), m_directory);
    }
    if (!m_village.ready())
    {
        ImGui::TextWrapped("마을 로딩 실패: %s", m_village.error().c_str());
        return;
    }
    if (m_lesson == 3)
    {
        render_jitter_comparison(context);
        return;
    }
    auto &settings = m_village_settings;
    const bool wide = ImGui::GetContentRegionAvail().x >= 820;
    if (!wide)
        ImGui::TextDisabled("KENNEY VILLAGE / 교육용 시간 필터");
    ImGui::SetNextItemWidth(wide ? 180 : ImGui::GetContentRegionAvail().x * .56f);
    ImGui::Combo("카메라", &settings.camera, "마을 전경\0주민 거리\0가림과 등장\0");
    if (wide) ImGui::SameLine();
    ImGui::Checkbox("일시정지", &settings.paused);
    ImGui::SameLine();
    if (ImGui::Button("나란히 비교"))
        m_large_village = true;
    if (wide) ImGui::SameLine();
    ImGui::SetNextItemWidth(wide ? 180 : ImGui::GetContentRegionAvail().x * .7f);
    ImGui::Combo("볼 영상", &m_village_view, "기준 렌더\0저해상도 확대\0시간 재구성\0진단\0");
    if (m_village_view == 3 || m_large_village)
        ImGui::Combo("진단", &settings.diagnostic, "선택 없음\0깊이\0모션\0이력 거부\0");
    if (settings.diagnostic == 2 && (m_village_view == 3 || m_large_village))
    {
        render_motion_controls();
    }
    if (m_village_view == 3 && settings.diagnostic == 1)
        ImGui::TextWrapped("검정=카메라 앞쪽에 가까움, 흰색=멀리 있음. 재질 색이 아니라 깊이입니다. 60 이상은 흰색으로 표시합니다.");
    if (m_village_view == 3 && settings.diagnostic == 3)
        ImGui::TextWrapped("빨강=이전 정보를 버린 픽셀. 주민이 지나간 자리와 건물 경계를 보세요. "
                           "림라이트가 아니며 새로 드러난 면도 빨강이 될 수 있습니다.");
    if (ImGui::CollapsingHeader("실험 설정"))
    {
        ImGui::Combo("입력 크기", &settings.resolution, "160 x 90\0 320 x 180\0 640 x 360\0");
        ImGui::Checkbox("카메라 정지", &settings.camera_paused);
        ImGui::SameLine();
        ImGui::Checkbox("주민 정지", &settings.residents_paused);
        if (ImGui::Checkbox("지터", &settings.jitter))
            m_village.reset_history();
        ImGui::SameLine();
        ImGui::Checkbox("모션 재투영", &settings.reproject);
        ImGui::Checkbox("깊이로 이력 거부", &settings.reject_depth);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("예상한 이전 깊이와 저장한 깊이가 다르면 이전 색을 쓰지 않습니다. 화면 밖 이력은 항상 버립니다.");
        ImGui::SliderFloat("이력 비중", &settings.history_weight, 0, .98f, "%.2f");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("사용 가능한 이전 정보의 비중입니다. 0은 현재만 사용, 0.9는 이전 90%% + 현재 10%%입니다.");
        if (ImGui::Button("이력 초기화"))
            m_village.reset_history();
    }
    if (!m_village.render(context.renderer().device(), context.renderer().device_context(), settings, ImGui::GetIO().DeltaTime))
    {
        ImGui::TextWrapped("%s", m_village.error().c_str());
        return;
    }
    const char *diagnostics[]{"진단 선택 없음", "깊이 / 가까움=검정", "모션 / 회색=0, 색=이전 위치 방향", "이력 거부 / 빨강=거부"};
    const char *titles[]{"기준 640 x 360 / 직접 렌더", "현재 저해상도 / 쌍선형 확대", "시간 재구성 / 교육용 필터",
                         diagnostics[settings.diagnostic]};
    ImGui::TextWrapped("%s", titles[m_village_view]);
    float width =
        max(16.0f, min(ImGui::GetContentRegionAvail().x, max(60.0f, ImGui::GetContentRegionAvail().y - 48) * 16 / 9));
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (ImGui::GetContentRegionAvail().x - width) * .5f);
    ImGui::Image(static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(m_village.view(m_village_view))),
                 {width, width * 9 / 16});
    ImGui::TextWrapped("건물 뒤에서 나오는 주민과 윤곽을 관찰하세요. '볼 영상'으로 같은 장면의 결과를 바꿔 봅니다.");
    if (m_large_village)
    {
        const auto *viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(
            {viewport->WorkPos.x + viewport->WorkSize.x * .5f, viewport->WorkPos.y + viewport->WorkSize.y * .5f},
            ImGuiCond_Always, {.5f, .5f});
        ImGui::SetNextWindowSize({min(1000.0f, viewport->WorkSize.x - 24), max(200.0f, viewport->WorkSize.y - 24)},
                                 ImGuiCond_Always);
        if (ImGui::Begin("마을 비교 확대", &m_large_village,
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse))
        {
            ImGui::Checkbox("일시정지", &settings.paused);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(180);
            ImGui::Combo("진단", &settings.diagnostic, "선택 없음\0깊이\0모션\0이력 거부\0");
            if (settings.diagnostic == 2)
            {
                render_motion_controls();
            }
            const float image_height = max(20.0f, (ImGui::GetContentRegionAvail().y - 96) / 2);
            if (ImGui::BeginTable("Village comparisons", 2, ImGuiTableFlags_SizingStretchSame))
            {
                for (int i = 0; i < 4; ++i)
                {
                    ImGui::TableNextColumn();
                    ImGui::TextWrapped("%s", i == 3 ? diagnostics[settings.diagnostic] : titles[i]);
                    width = min(ImGui::GetContentRegionAvail().x, image_height * 16 / 9);
                    ImGui::Image(static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(m_village.view(i))),
                                 {width, width * 9 / 16});
                }
                ImGui::EndTable();
            }
            if (ImGui::Button("비교 닫기"))
                m_large_village = false;
        }
        ImGui::End();
    }
}

void DlssMuseumPanel::render_jitter_comparison(ApplicationContext &context)
{
    auto &settings = m_village_settings;
    ImGui::TextWrapped("같은 장면 / 같은 입력 크기 / 샘플 위치만 변경");
    ImGui::SetNextItemWidth(160);
    bool reset = ImGui::Combo("입력 크기", &settings.resolution, "160 x 90\0 320 x 180\0 640 x 360\0");
    ImGui::Checkbox("천천히 재생", &m_jitter_playing);
    ImGui::SameLine();
    bool step = ImGui::Button("한 프레임");
    if (step) m_jitter_playing = false;
    ImGui::SameLine();
    reset |= ImGui::Button("누적 초기화");
    if (reset)
    {
        m_village.reset_history();
        m_jitter_frames = 0;
        m_jitter_clock = 0;
    }
    if (m_jitter_playing) m_jitter_clock += min(ImGui::GetIO().DeltaTime, .1f);
    if (!m_jitter_frames || step || (m_jitter_playing && m_jitter_clock >= .35f))
    {
        settings.paused = false;
        settings.camera_paused = settings.residents_paused = true;
        settings.jitter = settings.reproject = settings.reject_depth = settings.jitter_comparison = true;
        if (!m_village.render(context.renderer().device(), context.renderer().device_context(), settings, 1.0f / 60))
        {
            ImGui::TextWrapped("%s", m_village.error().c_str());
            return;
        }
        ++m_jitter_frames;
        m_jitter_clock = 0;
        m_jitter_analysis = {};
    }
    const int input_width = 160 << settings.resolution;
    const auto offset = m_village.jitter_uv();
    ImGui::TextWrapped("%u번째 관측 / 샘플 오프셋 (%+.2f, %+.2f) 입력 px",
                       m_jitter_frames, offset.x * input_width, offset.y * input_width * 9 / 16);
    ImGui::SetNextItemWidth(140);
    ImGui::SliderFloat("같은 영역 확대", &m_jitter_zoom, 1, 4, "%.1fx");
    if (ImGui::CollapsingHeader("관찰 영역 이동"))
    {
        ImGui::SliderFloat("가로 중심", &m_jitter_center_x, 0, 1);
        ImGui::SliderFloat("세로 중심", &m_jitter_center_y, 0, 1);
    }
    const float half = .5f / m_jitter_zoom;
    const float x = clamp(m_jitter_center_x, half, 1 - half);
    const float y = clamp(m_jitter_center_y, half, 1 - half);
    const int views[]{4, 1, 2, 0};
    const char *labels[]{"A 지터 끔 / 저해상도 확대", "B 지터 적용 / 현재 한 장",
                         "C 지터 + 누적 / 교육용 필터", "D 기준 / 640 x 360 직접 렌더"};
    const float image_height = clamp((ImGui::GetContentRegionAvail().y - 175) / 2, 80.0f, 230.0f);
    if (ImGui::BeginTable("Jitter comparisons", 2, ImGuiTableFlags_SizingStretchSame))
    {
        for (int i = 0; i < 4; ++i)
        {
            ImGui::TableNextColumn();
            ImGui::TextWrapped("%s", labels[i]);
            const float width = max(16.0f, min(ImGui::GetContentRegionAvail().x, image_height * 16 / 9));
            ImGui::Image(static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(m_village.view(views[i]))),
                         {width, width * 9 / 16}, {x - half, y - half}, {x + half, y + half});
        }
        ImGui::EndTable();
    }
    ImGui::TextWrapped("A는 고정, B는 지붕과 창틀 경계가 교대합니다. C는 유효한 이전 결과를 정렬해 85%% 섞습니다. "
                       "지터만으로 선명해지는 것은 아니며 이 단순 필터는 흐려질 수도 있습니다.");
    if (ImGui::Button("현재 네 영상 비교 분석"))
    {
        m_jitter_playing = false;
        m_jitter_analysis = m_village.analyze_jitter(context.renderer().device(), context.renderer().device_context());
    }
    if (m_jitter_analysis.valid)
    {
        const auto &a = m_jitter_analysis;
        ImGui::TextWrapped("전체 640 x 360 RGB 평균 절대 차이 (0~1, 확대 영역만의 값 아님)\n"
                           "A-D %.5f / B-D %.5f / C-D %.5f\nA-B %.5f",
                           a.reference_difference[0], a.reference_difference[1], a.reference_difference[2],
                           a.sampling_difference);
        ImGui::TextWrapped("D도 한 번 직접 렌더한 참고 영상입니다. 차이가 작다는 사실만으로 선명도나 시간 안정성이 "
                           "더 좋다고 판정할 수 없습니다. B-D에는 샘플 위치 이동에 따른 차이도 포함됩니다.");
    }
}

void DlssMuseumPanel::render_concept_model()
{
    ImGui::TextColored({.4f, .85f, .76f, 1}, "이 장의 관찰 모형");
    if (m_lesson == 8)
    {
        ImGui::TextWrapped("노출이 달라진 두 프레임을 같은 스케일로 맞추기");
        ImGui::SliderFloat("현재 노출 스케일", &m_exposure, .25f, 4, "%.2f");
        const float values[]{.4f, .4f * m_exposure, .4f * m_exposure};
        const char *labels[]{"이전 원본", "현재", "환산한 이전"};
        for (int i = 0; i < 3; ++i)
        {
            ImGui::Text("%s: %.2f", labels[i], values[i]);
            ImGui::ProgressBar(values[i] / 1.6f, {-1, 24}, "");
        }
        ImGui::TextWrapped("막대의 전체 범위는 0~1.60입니다. 이전 노출을 1로 가정하고 이전 값에 현재/이전 노출 비율을 "
                           "곱합니다. 같은 표면도 노출 스케일이 다르면 숫자가 달라집니다. 이 모형은 마을 밝기를 바꾸지 않습니다.");
    }
    if (m_lesson == 9 || m_lesson == 10)
    {
        ImGui::TextWrapped("준비 (기능을 만들 때)\n초기화 -> query_support -> 입력 크기 결정 -> create_feature");
        ImGui::Separator();
        ImGui::TextWrapped("반복 (매 렌더 프레임)\nRenderer: 색상 / 깊이 / 모션 + 지터 값\n"
                           "  -> evaluate -> 출력 / 후처리 / UI / Present");
        ImGui::Separator();
        ImGui::TextWrapped("종료 (GPU 사용 완료 후)\nrelease_feature -> SDK 종료");
        ImGui::Spacing();
        ImGui::TextWrapped("C++ 객체를 만들고 반복 호출한 뒤 정리하는 흐름과 연결해 보세요. 색상은 표면의 값, "
                           "깊이는 앞뒤 관계, 모션은 이전 위치를 찾는 단서, 지터는 이번 샘플 위치입니다.\n\n"
                           "이 지도는 연결 순서를 설명합니다. 이 앱은 NVIDIA SDK를 실행하지 않으며 비워 둔 NGX 함수는 그대로입니다.");
    }
    if (m_lesson == 12)
    {
        const char *names[]{"SR", "DLAA", "RR", "FG"};
        const char *roles[]{"낮은 해상도 입력 -> 높은 해상도 출력", "출력 해상도 입력 -> 경계의 계단과 깜빡임 완화",
                            "적은 광선 샘플의 신호 -> 재구성된 광선 추적 영상", "렌더된 프레임들 -> 추가 표시 프레임"};
        for (int i = 0; i < 4; ++i)
        {
            ImGui::TextColored({.4f, .85f, .76f, 1}, "%s", names[i]);
            ImGui::TextWrapped("%s", roles[i]);
            ImGui::Separator();
        }
        ImGui::TextWrapped("SR/DLAA는 공간의 픽셀, FG는 시간 사이의 표시 프레임에 주목하세요. RR은 광선 추적 신호를 "
                           "다룹니다. 여기서는 역할을 비교하며 실제 각 기능의 출력 비교를 실행하지 않습니다.");
    }
    if (m_lesson == 13)
    {
        ImGui::SliderFloat("실제 렌더 FPS", &m_fps, 20, 120, "%.0f");
        ImGui::TextWrapped("한 장을 추가하는 시간 순서 모형\n\n렌더 A -> 생성 G -> 렌더 B -> 생성 G -> 렌더 C\n\n"
                           "렌더 간격: %.2f ms\n표시 간격: %.2f ms (%.0f FPS)", 1000 / m_fps, 500 / m_fps, m_fps * 2);
        ImGui::Separator();
        ImGui::TextWrapped("시뮬레이션이 렌더와 같은 빈도라면 입력과 게임 상태 갱신 간격은 %.2f ms입니다. "
                           "G에는 새 게임 상태를 계산한 것이 아니라 중간 표시 영상을 넣습니다. 실제 지연은 생성 비용과 "
                           "렌더 대기열에도 영향을 받으므로 표시 FPS만으로 계산할 수 없습니다.\n\n"
                           "이 슬라이더는 숫자 모형이며 앱의 실제 FPS나 게임 진행 속도를 바꾸지 않습니다.", 1000 / m_fps);
    }
}

bool DlssMuseumPanel::verify_village(ApplicationContext &context)
{
    return m_village.ready() && m_village.verify_readback(context.renderer().device(), context.renderer().device_context());
}

bool DlssMuseumPanel::render(ApplicationContext &context)
{
    if (!in_exhibit())
    {
        render_title();
        return true;
    }
    const auto *viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::Begin("DLSS 학습 게임", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings);
    if (ImGui::Button("타이틀"))
    {
        save_progress();
        return_to_title();
    }
    ImGui::SameLine();
    int completed = 0;
    for (auto bits : m_progress)
        if (bits == 15)
            ++completed;
    ImGui::Text("DLSS MUSEUM / %s / 강의 %d / 14 완료", RenderConfig::version, completed);
    ImGui::Separator();
    ImGui::RadioButton("함께 보기", &m_focus_mode, 0);
    ImGui::SameLine();
    ImGui::RadioButton("강의 집중", &m_focus_mode, 1);
    ImGui::SameLine();
    ImGui::RadioButton("장면 집중", &m_focus_mode, 2);
    if (viewport->WorkSize.x >= 1100)
    {
        ImGui::SameLine();
        ImGui::Checkbox("목록", &m_show_outline);
    }
    ImGui::SetNextItemWidth(min(420.0f, ImGui::GetContentRegionAvail().x));
    if (ImGui::BeginCombo("##lesson", MuseumCourse::lessons[m_lesson].title))
    {
        for (int i = 0; i < 14; ++i)
            if (ImGui::Selectable(MuseumCourse::lessons[i].title, i == m_lesson))
            {
                select_lesson(i);
                save_progress();
            }
        ImGui::EndCombo();
    }
    ImGui::Separator();
    if (m_show_outline && viewport->WorkSize.x >= 1100)
    {
        ImGui::BeginChild("강의 목록", {205, 0}, true);
        ImGui::TextWrapped("튜토리얼 지도\n진행은 열람 기록입니다.");
        ImGui::Separator();
        for (int i = 0; i < 14; ++i)
        {
            ImGui::PushID(i);
            if (m_progress[i] == 15)
                ImGui::PushStyleColor(ImGuiCol_Text, {.4f, .85f, .65f, 1});
            if (ImGui::Selectable(MuseumCourse::lessons[i].title, m_lesson == i, 0, {0, 30}))
            {
                select_lesson(i);
                save_progress();
            }
            if (m_progress[i] == 15)
                ImGui::PopStyleColor();
            ImGui::PopID();
        }
        ImGui::TextWrapped("%s", m_save_status.c_str());
        ImGui::EndChild();
        ImGui::SameLine();
    }
    float available = ImGui::GetContentRegionAvail().x;
    const bool show_lesson = m_focus_mode != 2;
    const bool show_scene = m_focus_mode == 2 || (m_focus_mode == 0 && available >= 820);
    bool ok = true;
    m_simulation.update(m_settings);
    if (show_lesson)
    {
        ImGui::BeginChild("강의 본문", {show_scene ? available * .44f : available, 0}, true);
        if (!show_scene && m_focus_mode == 0)
            ImGui::TextWrapped("좁은 창에서는 '장면 집중'으로 관찰 화면을 열 수 있습니다.");
        ImGui::BeginChild("설명", {0, -84});
        ImGui::SetWindowFontScale(1.2f);
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + min(800.0f, ImGui::GetContentRegionAvail().x));
        render_lesson();
        ImGui::PopTextWrapPos();
        if (m_lesson_changed)
        {
            ImGui::SetScrollY(0);
            m_lesson_changed = false;
        }
        ImGui::EndChild();
        ImGui::Separator();
        ImGui::BeginDisabled(m_step == 0 && m_lesson == 0);
        if (ImGui::Button("이전", {70, 32}))
        {
            if (m_step > 0)
                --m_step;
            else
            {
                select_lesson(m_lesson - 1);
                m_step = 3;
            }
            m_lesson_changed = true;
            save_progress();
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button(m_step == 3 ? "강의 완료 / 다음" : "다음 단계", {-1, 32}))
        {
            m_progress[m_lesson] |= 1u << m_step;
            if (m_step < 3)
                ++m_step;
            else if (m_lesson < 13)
                select_lesson(m_lesson + 1);
            m_lesson_changed = true;
            save_progress();
        }
        ImGui::ProgressBar((m_step + 1) / 4.0f, {-1, 12}, "");
        ImGui::EndChild();
    }
    if (show_scene)
    {
        if (show_lesson)
            ImGui::SameLine();
        ImGui::BeginChild("관찰 실험", {0, 0}, true);
        if (m_lesson == 8 || m_lesson == 9 || m_lesson == 10 || m_lesson == 12 || m_lesson == 13)
            render_concept_model();
        else
        {
            if (ImGui::RadioButton("단순 도형", !m_village_mode))
                m_village_mode = false;
            ImGui::SameLine();
            if (ImGui::RadioButton("마을 실습", m_village_mode))
                m_village_mode = true;
            // Keep a valid independent snapshot for C++ exercises even while the village is visible.
            if (!m_village_mode)
            {
                ImGui::Combo(
                    "볼 영상", &m_shape_view,
                    "기준 / 직접 샘플\0최근접 / 픽셀 복사\0쌍선형 / 네 픽셀\0이전 프레임 / 정렬 전\0시간 혼합 / 모형\0");
                if (ImGui::CollapsingHeader("도형 실험 설정"))
                {
                    if (ImGui::Combo("도형 입력", &m_resolution, "16 x 9\0 32 x 18\0 64 x 36\0"))
                        m_settings.input_width = 16 << m_resolution;
                    ImGui::SliderFloat("확대 관찰", &m_zoom, 1, 4, "%.1fx");
                    ImGui::SliderFloat("장면 위치", &m_settings.position, -12, 12, "%.1f px");
                    if (m_room != 0)
                    {
                        ImGui::SliderFloat("이동량", &m_settings.movement, -8, 8, "%.1f px");
                        ImGui::SliderFloat("이전 비중", &m_settings.history_weight, 0, 1);
                        ImGui::Checkbox("지터 샘플", &m_settings.jitter);
                        ImGui::SameLine();
                        ImGui::Checkbox("재투영", &m_settings.reproject);
                        ImGui::Checkbox("재생", &m_playing);
                        ImGui::SameLine();
                        ImGui::Checkbox("모션 화살표", &m_show_vectors);
                    }
                }
                if (m_playing)
                {
                    m_settings.position += m_settings.movement * min(ImGui::GetIO().DeltaTime, .1f) * 30;
                    if (abs(m_settings.position) > 12)
                        m_settings.position = 0;
                }
            }
            m_simulation.update(m_settings);
            if (m_village_mode)
                render_village(context);
            else
            {
                for (unsigned int i = 0; i < static_cast<unsigned int>(MuseumSimulation::View::Count); ++i)
                {
                    auto pixels = m_simulation.rgba(static_cast<MuseumSimulation::View>(i));
                    ok &= context.renderer().upload_museum_image(i, pixels.data(), 128, 72);
                }
                const char *labels[]{"기준 / 직접 샘플", "최근접 / 픽셀 복사", "쌍선형 / 네 픽셀", "이전 프레임 / 정렬 전",
                                     "시간 혼합 / 모형"};
                render_image(context, static_cast<MuseumSimulation::View>(m_shape_view), labels[m_shape_view]);
                ImGui::TextWrapped(
                    "CPU 원리 모형 / 실제 DLSS 아님. 마을 실습에서는 실제 DX11 장면의 색상, 깊이와 모션을 관찰합니다.");
            }
        }
        ImGui::EndChild();
    }
    ImGui::End();
    render_exercise(context);
    return ok;
}
} // namespace Client
