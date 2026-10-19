#include "MainApp.h"
#include "imgui.h"
#include "Ui.h"
#include "code_catalog.h"
#include <algorithm>
#include <string>

namespace Lifecycle
{
using namespace std;
using namespace ImGui;

void MainApp::open_help(int topic)
{
    m_playing = false;
    m_help_topic = topic;
    m_open_help = true;
}

void MainApp::draw_comparison()
{
    const char* labels[]{"즉시 생성 / 삭제", "프레임 끝 지연 처리", "오브젝트 풀 재사용"};
    TextUnformatted("같은 요청, 같은 48개 슬롯을 비교합니다."); SameLine();
    if (SmallButton("비교 기준 설명")) open_help(1);
    const auto flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchSame;
    if (BeginTable("상태 비교", 4, flags))
    {
        TableSetupColumn("비교 항목", ImGuiTableColumnFlags_WidthFixed, 236 * m_scale);
        for (const auto* label : labels) TableSetupColumn(label);
        TableHeadersRow();
        const auto row = [&](const char* label, const array<string, 3>& values)
        {
            TableNextRow(); TableNextColumn(); TextUnformatted(label);
            const bool different = values[0] != values[1] || values[1] != values[2];
            for (const auto& value : values)
            {
                TableNextColumn();
                if (different) TableSetBgColor(ImGuiTableBgTarget_CellBg, Lab::Ui::amber_fill);
                TextUnformatted(value.c_str());
            }
        };
        array<string, 3> live, stored, pending, allocated, freed, updated, invalid, newborns;
        for (size_t i = 0; i < 3; ++i)
        {
            const auto& world = m_worlds[i]; const auto& c = world.counters();
            live[i] = to_string(c.active) + " / 48";
            stored[i] = to_string(c.stored) + "개";
            pending[i] = to_string(world.pending_deletes()) + " / " + to_string(world.pending_spawns());
            allocated[i] = to_string(c.allocations - m_before[i].allocations) + "회";
            freed[i] = to_string(c.frees - m_before[i].frees) + "회";
            updated[i] = to_string(m_updated[i]) + "개";
            size_t blocked = 0, newborn = 0;
            for (size_t slot = 0; slot < 48; ++slot)
            {
                const auto* entity = world.resolve(world.handle_at(slot));
                if (entity && entity->ticks == 0) ++newborn;
                if (m_has_requests && slot < (m_burst ? 48U : 12U) && !world.resolve(world.snapshot()[slot])) ++blocked;
            }
            newborns[i] = to_string(newborn) + "개";
            invalid[i] = m_has_requests ? to_string(blocked) + " / " + (m_burst ? "48" : "12") + " 차단" : "아직 삭제 요청 없음";
        }
        row("현재 접근 가능한 객체", live); row("현재 점유 객체", stored);
        row("대기 요청: 회수 / 생성", pending);
        row("이번 단계 힙 할당", allocated); row("이번 단계 힙 해제", freed);
        row("이번 프레임 갱신한 객체", updated); row("갱신 횟수가 0인 객체", newborns);
        row("삭제 전 핸들의 접근 차단", invalid);
        EndTable();
    }
    TextDisabled("강조된 행: 방식 간 값이 다름 / 할당과 해제: 방금 실행한 단계의 증가량");
    Spacing();
    TextUnformatted("슬롯 지도  |  번호를 클릭하면 세 방식의 같은 슬롯을 비교합니다.");
    bool show_slot = false;
    if (BeginTable("슬롯 지도", 3, ImGuiTableFlags_SizingStretchSame))
    {
        for (size_t i = 0; i < 3; ++i)
        {
            TableNextColumn(); PushID(static_cast<int>(i)); AlignTextToFramePadding(); TextUnformatted(labels[i]);
            const float width = max(18.0f, (GetContentRegionAvail().x - GetStyle().ItemSpacing.x * 7) / 8);
            for (size_t slot = 0; slot < 48; ++slot)
            {
                if (slot % 8) SameLine();
                const auto* entity = m_worlds[i].resolve(m_worlds[i].handle_at(slot));
                const ImVec4 color = !entity ? ImVec4(0.34f, 0.18f, 0.21f, 1) :
                    entity->ticks == 0 ? ImVec4(0.32f, 0.26f, 0.16f, 1) : ImVec4(0.15f, 0.29f, 0.26f, 1);
                PushStyleColor(ImGuiCol_Button, color);
                const string label = to_string(slot) + (!entity ? " X" : entity->ticks == 0 ? " N" : " U");
                if (Button(label.c_str(), ImVec2(width, 25 * m_scale)))
                {
                    m_playing = false; m_selected_slot = slot; show_slot = true;
                }
                PopStyleColor();
            }
            PopID();
        }
        EndTable();
    }
    if (show_slot) m_open_slot = true;
    TextUnformatted("N 호박색: 아직 갱신 안 됨     U 청록색: 갱신 이력 있음     X 빨강: 접근 불가");
    TextDisabled("초기 객체도 N입니다. 이번 프레임 갱신 수는 위 표에서 확인합니다.");
}

void MainApp::draw_performance()
{
    TextUnformatted("저장된 CPU 측정 결과  |  2026-10-17 / x64 Release / Core Ultra 9 275HX");
    TextWrapped("8,192개 객체의 별도 CLI 측정입니다. 48개 슬롯 장면의 실시간 성능이 아닙니다.");
    if (Button("측정 조건과 p99 설명")) open_help(3);
    static int workload = 1;
    RadioButton("매 프레임 512개 교체", &workload, 0); SameLine();
    RadioButton("60프레임마다 8,192개 전체 교체", &workload, 1);
    const char* labels[]{"즉시 생성 / 삭제", "프레임 끝 지연 처리", "오브젝트 풀 재사용"};
    // Rounded ranges from the immutable 2026-10-17 reference CSV, not live GUI timings.
    const char* p50[2][3]{{"127.0 ~ 180.9", "160.7 ~ 185.4", "126.6 ~ 133.0"},
        {"117.4 ~ 123.3", "117.4 ~ 123.6", "113.4 ~ 113.5"}};
    const char* p99[2][3]{{"180.2 ~ 251.6", "208.0 ~ 294.4", "172.2 ~ 286.8"},
        {"1552.2 ~ 1616.6", "1504.8 ~ 1650.5", "428.2 ~ 434.3"}};
    const float p99_max[2][3]{{251.6f, 294.4f, 286.8f}, {1616.6f, 1650.5f, 434.3f}};
    if (BeginTable("측정 결과", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
    {
        TableSetupColumn("방식"); TableSetupColumn("p50 범위 (us)"); TableSetupColumn("p99 범위 (us)");
        TableSetupColumn("p99 상한 / 1,800 us"); TableSetupColumn("할당 / 해제 (각각)"); TableHeadersRow();
        for (int i = 0; i < 3; ++i)
        {
            TableNextRow(); TableNextColumn(); TextUnformatted(labels[i]);
            TableNextColumn(); TextUnformatted(p50[workload][i]);
            TableNextColumn(); TextUnformatted(p99[workload][i]);
            TableNextColumn(); ProgressBar(p99_max[workload][i] / 1800.0f, ImVec2(-1, 0), "");
            TableNextColumn(); TextUnformatted(i == 2 ? "0회" : workload ? "81,920회" : "307,200회");
        }
        EndTable();
    }
    Spacing();
    TextWrapped(workload ? "관찰: 전체를 한꺼번에 교체하는 조건에서는 풀이 큰 프레임의 CPU 비용을 줄였습니다." :
        "관찰: 매 프레임 일부를 교체할 때는 풀의 p99가 즉시 방식보다 항상 낮지 않았습니다.");
    TextWrapped("지연 처리는 힙 할당과 해제를 프레임 끝으로 옮깁니다. 풀은 미리 확보한 공간을 재사용해 Entity별 힙 할당과 해제를 줄입니다.");
    Spacing();
    TextWrapped("단위 us = 마이크로초. 범위는 3회 반복 각각의 분위수 최솟값 ~ 최댓값입니다.");
    TextWrapped("GUI와 GPU 비용은 포함되지 않습니다. 실제 게임의 향상률을 뜻하지 않습니다.");
}

void MainApp::draw_popups()
{
    if (m_open_help) { OpenPopup("자세히 알아보기"); m_open_help = false; }
    if (m_open_slot) { OpenPopup("슬롯 상세 비교"); m_open_slot = false; }
    SetNextWindowSizeConstraints(ImVec2(0, 0), ImVec2(GetIO().DisplaySize.x - 32, GetIO().DisplaySize.y - 32));
    SetNextWindowSize(ImVec2(720 * m_scale, 0), ImGuiCond_Appearing);
    bool help_open = true;
    if (BeginPopupModal("자세히 알아보기", &help_open, ImGuiWindowFlags_AlwaysAutoResize))
    {
        const char* titles[]{"단계별로 읽는 방법", "세 방식의 비교 기준", "숫자와 색의 의미", "CPU 측정 결과 읽기"};
        const char* descriptions[]{
            "1. 생성 / 삭제 요청\n프레임 시작에 갱신 대상 핸들을 고정합니다. 선택한 수만큼 기존 객체를 삭제하고 같은 수를 생성 요청합니다. 즉시 방식은 바로 교체하고, 지연 방식과 풀은 회수 / 생성 요청을 쌓습니다.\n\n2. 기존 객체 갱신\n시작 시점의 핸들 중 아직 유효한 객체만 한 번 갱신합니다. 삭제한 객체와 이번에 생성한 객체는 갱신하지 않습니다.\n\n3. 프레임 끝 반영\n지연 방식은 기존 객체를 해제한 뒤 새로 할당합니다. 풀은 슬롯을 반환한 뒤 전체 상태를 초기화해 재사용합니다. 세 방식의 살아 있는 객체 상태가 다시 같아집니다.\n\n다음 프레임에 살아남은 새 객체가 첫 갱신을 받습니다. 전체 교체에서는 매번 모두 삭제되므로 갱신 참여가 0개일 수 있습니다.",
            "세 방식 모두 48개 객체로 시작하고, 같은 수의 삭제 / 생성 요청을 받습니다. 삭제 순간에 핸들의 세대 번호를 바꾸므로 예전 핸들은 즉시 무효가 됩니다.\n\n즉시 생성 / 삭제: 요청 단계에 힙 할당과 해제를 수행합니다.\n프레임 끝 지연 처리: 논리적으로 먼저 죽이고 실제 회수와 생성을 프레임 끝에 수행합니다. 힙 할당과 해제 자체는 사라지지 않습니다.\n오브젝트 풀: 48개 Entity 공간을 미리 확보합니다. 프레임 끝에 슬롯을 반환하고 Entity 전체를 초기화합니다.\n\n중간 단계의 객체 수는 다를 수 있습니다. 같은 단계끼리 비교하고, 프레임 끝에서 결과가 일치하는지 확인하세요. 지연 처리만으로 참조가 안전해지는 것은 아닙니다. 세대 검사와 프레임 경계 규칙이 함께 필요합니다.",
            "접근 가능한 객체: 현재 핸들로 조회할 수 있는 객체 수입니다.\n점유 객체: 아직 회수하지 않은 객체도 포함합니다. 풀의 예약 메모리 사용량을 뜻하지 않습니다.\n대기 요청: 프레임 끝에 처리할 회수 / 생성 수입니다.\n이번 단계 힙 할당 / 해제: 방금 누른 단계에서 증가한 Entity별 횟수입니다. 초기 생성과 컨테이너 할당은 제외합니다.\n이번 프레임 갱신: 실제 갱신한 객체 수입니다. 요청 단계에서 0으로 초기화합니다.\n\nN: 누적 갱신 횟수 0. 초기 객체와 새 객체가 모두 해당합니다.\nU: 누적 갱신 횟수 1 이상. 이번 프레임 갱신 여부와는 다릅니다.\nX: 논리적으로 죽어 접근할 수 없는 슬롯입니다.\n\n슬롯 번호가 같아도 객체는 바뀔 수 있습니다. 슬롯을 클릭하면 세대 번호, 객체 ID와 시작 핸들의 유효성을 함께 비교할 수 있습니다.",
            "128바이트 Entity 8,192개를 사용했습니다. 조건별로 120프레임 워밍업 후 600프레임을 측정하고 3회 반복했으며 실행 순서를 순환했습니다.\n\np50은 표본의 절반이 그 값 이하인 시간, p99는 표본의 99%가 그 값 이하인 시간입니다. p99는 큰 프레임 지연을 비교하는 지표이며 최댓값은 아닙니다.\n\n표의 범위는 3회 각각의 분위수 최솟값과 최댓값입니다. 막대는 p99 범위의 상한을 동일한 1,800 us 축에 표시합니다. 합친 표본의 분위수나 신뢰 구간이 아닙니다.\n\n스냅샷, 요청, 갱신과 프레임 끝 반영을 포함하고 GUI, GPU, CSV 기록과 최종 소멸은 제외했습니다. 풀도 준비 단계에서 메모리를 할당하며 낮은 점유율에서도 예약 용량을 유지합니다.\n\n원시 기록: reports/reference/2026-10-17/summary.csv, frames.csv. CPU 주파수와 백그라운드 작업을 고정하지 않은 한 PC의 합성 실험입니다."
        };
        TextUnformatted(titles[m_help_topic]); Separator();
        PushTextWrapPos(GetCursorPosX() + 660 * m_scale);
        TextUnformatted(descriptions[m_help_topic]); PopTextWrapPos(); Spacing();
        if (Button("닫기", ImVec2(110 * m_scale, 0)) || IsKeyPressed(ImGuiKey_Escape)) CloseCurrentPopup();
        EndPopup();
    }
    SetNextWindowSizeConstraints(ImVec2(0, 0), ImVec2(GetIO().DisplaySize.x - 32, GetIO().DisplaySize.y - 32));
    SetNextWindowSize(ImVec2(800 * m_scale, 0), ImGuiCond_Appearing);
    bool slot_open = true;
    if (BeginPopupModal("슬롯 상세 비교", &slot_open, ImGuiWindowFlags_AlwaysAutoResize))
    {
        Text("슬롯 %zu의 현재 상태", m_selected_slot);
        TextWrapped("같은 슬롯을 재사용해도 세대가 달라집니다. 삭제 전 핸들은 새 객체를 가리키지 않습니다.");
        if (BeginTable("슬롯 상세", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
        {
            TableSetupColumn("항목"); TableSetupColumn("즉시 처리"); TableSetupColumn("지연 처리"); TableSetupColumn("풀 재사용"); TableHeadersRow();
            for (int row = 0; row < 6; ++row)
            {
                const char* names[]{"현재 세대", "현재 객체 ID", "누적 갱신 횟수", "프레임 시작 세대", "시작 핸들 접근", "누적 할당 / 해제"};
                TableNextRow(); TableNextColumn(); TextUnformatted(names[row]);
                for (const auto& world : m_worlds)
                {
                    TableNextColumn();
                    const auto current = world.handle_at(m_selected_slot);
                    const auto* entity = world.resolve(current);
                    if (row == 0) Text("%llu", current.generation);
                    if (row == 1) { if (entity) Text("%llu", entity->id); else TextUnformatted("접근 불가"); }
                    if (row == 2) { if (entity) Text("%llu회", entity->ticks); else TextUnformatted("접근 불가"); }
                    if (row == 3 || row == 4)
                    {
                        if (!m_has_requests) TextUnformatted("프레임 시작 전");
                        else if (row == 3) Text("%llu", world.snapshot()[m_selected_slot].generation);
                        else TextUnformatted(world.resolve(world.snapshot()[m_selected_slot]) ? "유효 (생존)" : "차단 (삭제)");
                    }
                    if (row == 5) Text("%llu / %llu회", world.counters().allocations, world.counters().frees);
                }
            }
            EndTable();
        }
        TextWrapped("누적 할당 / 해제는 초기 Entity 생성부터의 횟수입니다. 풀 준비 시의 컨테이너 할당은 제외합니다.");
        if (Button("닫기", ImVec2(110 * m_scale, 0)) || IsKeyPressed(ImGuiKey_Escape)) CloseCurrentPopup();
        EndPopup();
    }
}

void MainApp::draw_controls()
{
    const bool popup = IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    if (!popup)
    {
        if (Shortcut(ImGuiKey_RightArrow)) { m_playing = false; advance(); }
        if (Shortcut(ImGuiKey_Space)) { m_playing = !m_playing; m_last_step = GetTime(); }
        if (Shortcut(ImGuiKey_R)) reset();
        if (Shortcut(ImGuiKey_B)) { m_burst = !m_burst; reset(); }
        if (Shortcut(ImGuiKey_F1)) open_help(0);
    }
    const char* next[]{"1. 생성 / 삭제 요청", "2. 기존 객체 갱신", "3. 프레임 끝 반영"};
    if (Button((string("다음: ") + next[m_phase] + " [Right]").c_str(), ImVec2(300 * m_scale, 0))) { m_playing = false; advance(); }
    SameLine();
    if (Button(m_playing ? "일시정지 [Space]" : "자동 재생 [Space]")) { m_playing = !m_playing; m_last_step = GetTime(); }
    SameLine(); if (Button("초기화 [R]")) reset();
    SameLine(); if (Button("사용 방법 [F1]")) open_help(0);
    bool burst = m_burst;
    if (Checkbox("전체 48개 교체 [B]", &burst)) { m_burst = burst; reset(); }
    SameLine(); TextDisabled(m_burst ? "48개 삭제 + 48개 생성" : "12개 삭제 + 12개 생성");
    SameLine(); SetNextItemWidth(145 * m_scale); SliderFloat("단계 간격", &m_step_seconds, 0.5f, 3.0f, "%.1f초");
    if (m_playing && !popup && GetTime() - m_last_step >= m_step_seconds) { advance(); m_last_step = GetTime(); }
    const char* phases[]{"프레임 끝 반영 완료", "생성 / 삭제 요청 완료", "기존 객체 갱신 완료"};
    Text("완료한 프레임 %zu  |  %s  |  %s", m_frame, m_has_requests ? phases[m_phase] : "초기 상태", m_playing ? "재생 중" : "일시정지");
    const char* insights[]{
        "프레임 끝: 객체 상태는 같아졌지만, 힙 할당 / 해제의 시점과 횟수는 다릅니다.",
        "요청 후: 즉시 방식은 이미 교체했습니다. 지연 방식과 풀은 죽은 객체를 아직 점유합니다.",
        "갱신 후: 살아남은 기존 객체만 갱신했습니다. 삭제한 객체와 새 객체는 제외됩니다."};
    TextWrapped(m_has_requests ? insights[m_phase] : "먼저 '다음: 생성 / 삭제 요청'을 누르면 방식 간 차이가 드러납니다.");
    Spacing();
}

void MainApp::draw()
{
    const auto* viewport = GetMainViewport();
    SetNextWindowPos(viewport->WorkPos); SetNextWindowSize(viewport->WorkSize);
    Begin("라이프사이클랩", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
    TextUnformatted("객체 수명 비교 실험실"); SameLine(); TextDisabled("LifecycleLab");
    TextWrapped("생성하고, 갱신하고, 삭제하는 시점이 달라지면 무엇이 바뀔까요?"); Separator();
    if (BeginTabBar("비교 보기"))
    {
        if (BeginTabItem("수명 단계 비교")) { draw_controls(); draw_comparison(); EndTabItem(); }
        if (BeginTabItem("성능 측정 결과")) { m_playing = false; draw_performance(); EndTabItem(); }
        if (BeginTabItem("핵심 코드 비교")) { m_playing = false; Lab::Ui::code_compare(code_catalog); EndTabItem(); }
        EndTabBar();
    }
    Spacing(); if (SmallButton("숫자 / 색 / 메모리 설명")) open_help(2);
    draw_popups(); End();
}
}
