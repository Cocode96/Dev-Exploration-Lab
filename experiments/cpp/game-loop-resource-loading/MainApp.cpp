#include "MainApp.h"
#include "Experiment.h"
#include "Window.h"
#include "Ui.h"
#include "code_catalog.h"
#include "define_version.h"
#include <array>
#include <string>
using namespace ImGui;
int MainApp::run()
{
    Lab::Window window;
    std::array<Experiment, 2> runs;
    int active = -1;
    bool auto_next = false;
    float budget = 2;
    const auto directory =
        std::filesystem::temp_directory_path() / "GameLoopResourceLab-assets-v1-1024";
    Experiment::fixtures(directory, 24, 1024);
    return window.run(L"리소스 로딩 비교 " LAB_VERSION_WIDE, [&](ID3D11Device *device,
                                                                 ID3D11DeviceContext
                                                                     *context) {
        if (active >= 0)
        {
            runs[active].step();
            if (!runs[active].running())
            {
                if (active == 0 && auto_next)
                {
                    active = 1;
                    runs[1].start(device, context, directory, 24, true, budget);
                }
                else
                {
                    active = -1;
                    auto_next = false;
                }
            }
        }
        Lab::Ui::begin("리소스 로딩 비교", "같은 P6 이미지 24개를 실제로 읽고 RGBA로 "
                                           "변환한 뒤 Direct3D 11 텍스처로 올립니다.");
        if (BeginTabBar("탭"))
        {
            if (BeginTabItem("실행 비교"))
            {
                BeginDisabled(active >= 0);
                if (Button("두 방식 순서대로 측정"))
                {
                    active = 0;
                    auto_next = true;
                    runs[0].start(device, context, directory, 24, false, budget);
                }
                SameLine();
                if (Button("동기 방식만"))
                {
                    active = 0;
                    runs[0].start(device, context, directory, 24, false, budget);
                }
                SameLine();
                if (Button("백그라운드 방식만"))
                {
                    active = 1;
                    runs[1].start(device, context, directory, 24, true, budget);
                }
                SameLine();
                SetNextItemWidth(150);
                SliderFloat("업로드 예산 ms", &budget, .5f, 8, "%.1f");
                EndDisabled();
                Lab::Ui::help(
                    "측정 설명", "어디에서 프레임이 멈추는가",
                    "동기 방식은 한 번의 프레임 작업에서 파일 읽기, 변환, 전체 "
                    "업로드를 수행합니다. 백그라운드 방식은 읽기와 변환을 작업 "
                    "스레드에서 끝내고 메인 스레드가 예산만큼 업로드합니다.\n\n예산은 "
                    "업로드 한 개를 끝낸 뒤 검사하므로 한 개가 오래 걸리면 초과할 수 "
                    "있습니다. 작업 스레드에서 Direct3D 즉시 컨텍스트를 호출하지 "
                    "않습니다.\n\n읽기 시간 = 실제 파일 읽기, 디코드 = P6 RGB에서 RGBA "
                    "변환, CPU 제출 = 텍스처/쿼리 생성과 API 호출, GPU 구간 = "
                    "UpdateSubresource 전후 타임스탬프입니다. GPU 구간은 드라이버가 "
                    "기록한 구간이며 디스크 시간이나 순수 전송 대역폭이 "
                    "아닙니다.\n\n최대 프레임 작업은 step() 함수의 CPU 벽시계 "
                    "시간입니다. 전체 렌더링 프레임 시간이나 게임 FPS가 아닙니다. 완료 "
                    "시간에는 백그라운드 대기와 GPU 결과 확인까지 "
                    "포함합니다.\n\n이미지 생성은 측정 전에 수행하므로 OS 파일 캐시는 "
                    "대체로 따뜻합니다. 두 방식의 순서 영향을 줄이려면 개별 재측정 "
                    "또는 순서를 번갈아 실행하는 --benchmark를 사용하세요.\n\nCPU "
                    "디코딩 결과를 모두 보관한 뒤 업로드합니다. 스트리밍, 압축 이미지, "
                    "VRAM 예산 관리까지 구현한 로더는 아닙니다.");
                TextColored(active >= 0 ? Lab::Ui::difference : Lab::Ui::accent, "%s",
                            active >= 0 ? "측정 중 / 완료되면 비교표가 확정됩니다."
                                        : "준비 / 각 결과의 상태를 확인하세요.");
                if (BeginTable("지표", 3,
                               ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
                {
                    TableSetupColumn("측정 항목");
                    TableSetupColumn("동기 읽기 + 전체 업로드");
                    TableSetupColumn("백그라운드 + 분할 업로드");
                    TableHeadersRow();
                    TableNextRow();
                    TableNextColumn();
                    TextUnformatted("진행 상태");
                    for (auto &run : runs)
                    {
                        TableNextColumn();
                        TextUnformatted(
                            run.running() ? "진행 중"
                                          : (run.stats().complete ? "완료" : "미실행"));
                    }
                    auto row = [&](const char *label, auto value) {
                        TableNextRow();
                        TableNextColumn();
                        TextUnformatted(label);
                        for (int i = 0; i < 2; ++i)
                        {
                            TableNextColumn();
                            if (i && runs[0].stats().complete &&
                                runs[1].stats().complete &&
                                std::string(label) == "최대 프레임 작업 (ms)")
                                TableSetBgColor(ImGuiTableBgTarget_CellBg,
                                                Lab::Ui::amber_fill);
                            if (!runs[i].running() && !runs[i].stats().complete)
                                TextDisabled("-");
                            else
                                Text("%.3f", value(runs[i].stats()));
                        }
                    };
                    row("파일 읽기 (ms)", [](const auto &s) { return s.read_ms; });
                    row("RGBA 변환 (ms)", [](const auto &s) { return s.decode_ms; });
                    row("CPU 제출 합계 (ms)",
                        [](const auto &s) { return s.submit_ms; });
                    row("GPU 구간 합계 (ms)", [](const auto &s) { return s.gpu_ms; });
                    row("최대 프레임 작업 (ms)",
                        [](const auto &s) { return s.max_step_ms; });
                    row("완료까지 경과 (ms)", [](const auto &s) { return s.total_ms; });
                    row("업로드 완료 개수",
                        [](const auto &s) { return double(s.uploaded); });
                    EndTable();
                }
                for (int i = 0; i < 2; ++i)
                    if (!runs[i].stats().gpu_valid)
                        TextColored(
                            Lab::Ui::danger,
                            "%s GPU 타이밍 무효: 위 GPU 수치를 비교에 사용하지 마세요.",
                            i ? "백그라운드" : "동기");
                if (BeginTable("이미지", 2, ImGuiTableFlags_SizingStretchSame))
                {
                    for (int i = 0; i < 2; ++i)
                    {
                        TableNextColumn();
                        TextUnformatted(i ? "백그라운드 업로드 결과"
                                          : "동기 업로드 결과");
                        if (auto *view = runs[i].preview())
                            Image((ImTextureID)view, ImVec2(180, 180));
                        else
                        {
                            TextDisabled("측정 후 실제 GPU 텍스처가 표시됩니다.");
                            Dummy(ImVec2(180, 160));
                        }
                    }
                    EndTable();
                }
                TextWrapped("24개 x 1024 x 1024 / 원본 RGB 약 72 MiB / 디코딩 RGBA 약 "
                            "96 MiB. 파일 캐시와 GPU 상태에 따라 매번 달라집니다.");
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
