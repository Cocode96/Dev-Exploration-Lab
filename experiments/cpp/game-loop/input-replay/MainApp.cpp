#include "MainApp.h"
#include "Experiment.h"
#include "Window.h"
#include "Ui.h"
#include "code_catalog.h"
#include "define_version.h"
#include <algorithm>
#include <string>
using namespace ImGui;
int MainApp::run()
{
    Lab::Window window;
    int fps = 60, cursor = 0, change_tick = 100;
    bool tamper = false, frame_sampled = false, alter_seed = false, playing = false;
    float budget = 0;
    auto source = Experiment::record(42);
    auto reference = Experiment::replay(source, 120);
    auto replay = reference;
    int difference = -1;
    auto rebuild = [&]() {
        auto r = Experiment::decode(Experiment::encode(source));
        if (tamper)
            r.inputs[change_tick].fire = !r.inputs[change_tick].fire;
        if (alter_seed)
            ++r.seed;
        replay = Experiment::replay(r, fps, frame_sampled);
        difference = Experiment::first_difference(reference, replay);
        playing = false;
        cursor = 0;
        budget = 0;
    };
    return window.run(L"입력 재생 비교 " LAB_VERSION_WIDE, [&](ID3D11Device *,
                                                               ID3D11DeviceContext *) {
        Lab::Ui::begin("입력 재생 비교",
                       "틱 번호와 입력, 시드를 저장합니다. 원본과 재생의 모든 틱 "
                       "상태를 대조하고 최초 차이를 찾습니다.");
        if (BeginTabBar("탭"))
        {
            if (BeginTabItem("실행 비교"))
            {
                bool changed = false;
                for (int rate : {30, 60, 144})
                {
                    if (rate != 30)
                        SameLine();
                    changed |= RadioButton((std::to_string(rate) + " FPS").c_str(),
                                           &fps, rate);
                }
                SameLine();
                changed |= Checkbox("프레임 입력 재사용", &frame_sampled);
                SameLine();
                changed |= Checkbox("시드 변경", &alter_seed);
                changed |= Checkbox("발사 입력 한 틱 변경", &tamper);
                SameLine();
                SetNextItemWidth(200);
                changed |= SliderInt("변경할 틱", &change_tick, 0, 239);
                if (changed)
                    rebuild();
                if (Button(playing ? "일시 정지" : "재생"))
                {
                    if (cursor == 239)
                        cursor = 0;
                    playing = !playing;
                }
                SameLine();
                if (Button("한 틱 진행"))
                {
                    playing = false;
                    cursor = std::min(239, cursor + 1);
                }
                SameLine();
                if (Button("처음으로"))
                {
                    playing = false;
                    cursor = 0;
                }
                SameLine();
                if (Lab::Ui::help(
                        "설명", "입력 재현의 조건",
                        "원본은 120 Hz 틱별 입력입니다. 재생 FPS는 한 화면 프레임에 "
                        "처리하는 틱 수만 바꿉니다.\n\n정상 재생은 각 틱의 입력을 "
                        "읽습니다. '프레임 입력 재사용'은 해당 프레임의 첫 입력을 여러 "
                        "틱에 재사용하는 잘못된 예입니다. 발사와 방향 전환이 달라질 수 "
                        "있습니다.\n\n위의 일치 판정은 최종 위치만 보지 않고 위치, "
                        "속도, 점수, 난수 상태를 모든 틱에서 비교합니다. 최초 차이는 "
                        "0부터 세는 틱 번호입니다.\n\n이 실험의 정수 연산, 같은 빌드와 "
                        "동일 환경에서 검증합니다. 고정 시간 간격만으로 다른 플랫폼, "
                        "부동소수점, 물리 엔진까지 결정적이라고 보장하지 "
                        "않습니다.\n\n파일은 버전, 시드, 연속 틱 번호, 입력과 체크섬을 "
                        "검사합니다. 체크섬은 손상 검출용이며 보안 서명이 아닙니다."))
                    playing = false;
                if (playing && !Lab::Ui::modal_open())
                {
                    budget += GetIO().DeltaTime * 30;
                    while (budget >= 1 && cursor < 239)
                    {
                        ++cursor;
                        budget -= 1;
                    }
                    if (cursor == 239)
                        playing = false;
                }
                SetNextItemWidth(-1);
                if (SliderInt("##관찰틱", &cursor, 0, 239, "관찰 틱 %d"))
                    playing = false;
                TextColored(difference < 0 ? Lab::Ui::accent : Lab::Ui::difference,
                            "전체 240틱 판정: %s",
                            difference < 0 ? "모든 상태 일치" : "차이 발생");
                if (difference >= 0)
                {
                    SameLine();
                    Text("최초 차이: %d틱", difference);
                    SameLine();
                    if (Button("최초 차이로 이동"))
                    {
                        cursor = difference;
                        playing = false;
                    }
                }
                const auto &a = reference[cursor];
                const auto &b = replay[cursor];
                if (BeginTable("상태", 3,
                               ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
                {
                    TableSetupColumn("관찰 상태");
                    TableSetupColumn("원본");
                    TableSetupColumn("재생");
                    TableHeadersRow();
                    auto row = [&](const char *name, long long left, long long right) {
                        TableNextRow();
                        TableNextColumn();
                        TextUnformatted(name);
                        TableNextColumn();
                        Text("%lld", left);
                        TableNextColumn();
                        if (left != right)
                            TableSetBgColor(ImGuiTableBgTarget_CellBg,
                                            Lab::Ui::amber_fill);
                        Text("%lld", right);
                    };
                    row("위치", a.x, b.x);
                    row("속도", a.velocity, b.velocity);
                    row("점수", a.score, b.score);
                    row("난수 상태", a.random, b.random);
                    EndTable();
                }
                TextUnformatted(
                    "전체 위치 기록 / 흰색: 원본 / 청록색: 재생 / 세로선: 관찰 틱");
                const auto p = GetCursorScreenPos();
                const float w = GetContentRegionAvail().x, h = 180 * window.scale();
                auto *d = GetWindowDrawList();
                d->AddRectFilled(p, ImVec2(p.x + w, p.y + h), Lab::Ui::panel);
                auto point = [&](int tick, int x) {
                    return ImVec2(p.x + float(tick) / 239 * w,
                                  p.y + h * .5f - float(x) / 1000 * h);
                };
                for (int i = 1; i < 240; ++i)
                {
                    d->AddLine(point(i - 1, reference[i - 1].x),
                               point(i, reference[i].x),
                               ColorConvertFloat4ToU32(Lab::Ui::text), 3);
                    d->AddLine(point(i - 1, replay[i - 1].x), point(i, replay[i].x),
                               ColorConvertFloat4ToU32(Lab::Ui::accent), 1);
                }
                const float x = p.x + float(cursor) / 239 * w;
                d->AddLine(ImVec2(x, p.y), ImVec2(x, p.y + h),
                           ColorConvertFloat4ToU32(Lab::Ui::difference));
                Dummy(ImVec2(w, h));
                TextWrapped("원본 입력: 이동 %d / 발사 %s. 위치가 같아도 점수와 난수 "
                            "상태는 다를 수 있습니다.",
                            source.inputs[cursor].move,
                            source.inputs[cursor].fire ? "있음" : "없음");
                EndTabItem();
            }
            if (BeginTabItem("핵심 코드 비교"))
            {
                playing = false;
                Lab::Ui::code_compare(code_catalog);
                EndTabItem();
            }
            EndTabBar();
        }
        Lab::Ui::end();
    });
}
