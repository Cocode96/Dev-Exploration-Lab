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
    int count = 256, seed = 42;
    float cell = 64, applied_cell = 64;
    bool dense = false;
    auto boxes = Experiment::scene(count, dense, 42);
    auto a = Experiment::naive(boxes), b = Experiment::grid(boxes, cell);
    auto rebuild = [&]() {
        applied_cell = cell;
        boxes = Experiment::scene(count, dense, static_cast<uint32_t>(seed));
        a = Experiment::naive(boxes);
        b = Experiment::grid(boxes, cell);
    };
    return window.run(L"충돌 후보 비교 " LAB_VERSION_WIDE, [&](ID3D11Device *,
                                                               ID3D11DeviceContext *) {
        Lab::Ui::begin("충돌 후보 비교",
                       "같은 사각형을 전체 쌍 검사와 균일 격자로 비교합니다. 후보 "
                       "감소와 실제 충돌 일치를 함께 확인하세요.");
        if (BeginTabBar("탭"))
        {
            if (BeginTabItem("실행 비교"))
            {
                SetNextItemWidth(180);
                SliderInt("객체 수", &count, 16, 2048);
                SameLine();
                SetNextItemWidth(150);
                SliderFloat("셀 크기", &cell, 16, 256, "%.0f");
                SameLine();
                Checkbox("밀집 장면", &dense);
                SetNextItemWidth(180);
                InputInt("시드", &seed);
                SameLine();
                if (Button("조건 적용 / 다시 측정"))
                    rebuild();
                SameLine();
                Lab::Ui::help(
                    "설명", "충돌 후보와 실제 충돌",
                    "전체 쌍 검사는 모든 조합을 검사합니다. 격자는 객체가 닿는 모든 "
                    "셀에 등록한 뒤 같은 셀의 쌍을 모으고 중복을 제거합니다.\n\n접촉한 "
                    "경계도 충돌입니다. 셀이 너무 크거나 객체가 한곳에 몰리면 후보가 "
                    "줄지 않고 격자 구축 비용이 더 클 수 있습니다.\n\nCPU 시간은 후보 "
                    "생성, 중복 제거, 정확한 AABB 검사와 결과 보관을 포함한 한 번의 "
                    "측정입니다. GUI 렌더링 시간은 제외합니다. 반복 측정은 "
                    "--benchmark를 사용하세요.\n\n흰 테두리 = 객체, 호박색 = 실제 "
                    "충돌에 참여한 객체. 우측은 같은 위치에 격자를 겹칩니다.");
                Text("적용된 객체 %zu개 / 후보 감소 %.1f%%", boxes.size(),
                     a.candidates.empty()
                         ? 0
                         : 100. * (1. - double(b.candidates.size()) /
                                            double(a.candidates.size())));
                TextColored(a.hits == b.hits ? Lab::Ui::accent : Lab::Ui::danger,
                            "충돌 쌍 전체 대조: %s",
                            a.hits == b.hits ? "일치" : "불일치");
                if (BeginTable("지표", 3,
                               ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
                {
                    TableSetupColumn("측정 항목");
                    TableSetupColumn("전체 쌍");
                    TableSetupColumn("균일 격자");
                    TableHeadersRow();
                    auto row = [&](const char *label, const std::string &l,
                                   const std::string &r) {
                        TableNextRow();
                        TableNextColumn();
                        TextUnformatted(label);
                        TableNextColumn();
                        TextUnformatted(l.c_str());
                        TableNextColumn();
                        if (l != r) TableSetBgColor(ImGuiTableBgTarget_CellBg, Lab::Ui::amber_fill);
                        TextUnformatted(r.c_str());
                    };
                    row("검사 후보 수", std::to_string(a.candidates.size()),
                        std::to_string(b.candidates.size()));
                    row("실제 충돌 수", std::to_string(a.hits.size()),
                        std::to_string(b.hits.size()));
                    row("CPU 시간 (ms)", std::to_string(a.milliseconds),
                        std::to_string(b.milliseconds));
                    row("셀 등록 횟수", "해당 없음", std::to_string(b.memberships));
                    EndTable();
                }
                if (BeginTable("장면", 2, ImGuiTableFlags_SizingStretchSame))
                {
                    for (int side = 0; side < 2; ++side)
                    {
                        TableNextColumn();
                        TextUnformatted(side ? "균일 격자 / 동일한 장면"
                                             : "전체 쌍 / 원본 장면");
                        const auto p = GetCursorScreenPos();
                        float size =
                            std::min(GetContentRegionAvail().x, 340.f * window.scale());
                        auto *d = GetWindowDrawList();
                        d->AddRectFilled(p, ImVec2(p.x + size, p.y + size),
                                         Lab::Ui::panel);
                        const float s = size / 1024;
                        if (side)
                            for (float v = 0; v <= 1024; v += applied_cell)
                            {
                                d->AddLine(ImVec2(p.x + v * s, p.y),
                                           ImVec2(p.x + v * s, p.y + size),
                                           Lab::Ui::grid);
                                d->AddLine(ImVec2(p.x, p.y + v * s),
                                           ImVec2(p.x + size, p.y + v * s),
                                           Lab::Ui::grid);
                            }
                        std::vector<bool> hit(boxes.size());
                        for (auto key : a.hits)
                        {
                            hit[size_t(key >> 32)] = true;
                            hit[size_t(key & 0xffffffffu)] = true;
                        }
                        for (size_t i = 0; i < boxes.size(); ++i)
                        {
                            const auto &r = boxes[i];
                            d->AddRect(
                                ImVec2(p.x + r.x * s, p.y + r.y * s),
                                ImVec2(p.x + (r.x + r.w) * s, p.y + (r.y + r.h) * s),
                                ColorConvertFloat4ToU32(hit[i] ? Lab::Ui::difference
                                                               : Lab::Ui::text));
                        }
                        Dummy(ImVec2(size, size));
                    }
                    EndTable();
                }
                EndTabItem();
            }
            if (BeginTabItem("핵심 코드 비교"))
            {
                Lab::Ui::code_compare(code_catalog);
                EndTabItem();
            }
            EndTabBar();
        }
        Lab::Ui::end();
    });
}
