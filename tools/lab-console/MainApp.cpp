#include "MainApp.h"
#include "Runner.h"
#include "Ui.h"
#include "Window.h"
#include "define_version.h"
#include <algorithm>
#include <chrono>
#include <cstring>
namespace LabConsole
{
using namespace std;
using namespace ImGui;
namespace fs = std::filesystem;
namespace
{
constexpr const char *step_results[]{"안 함", "같음", "다름"};
ImVec4 color(Mark mark)
{
    switch (mark)
    {
    case Mark::good:
        return Lab::Ui::accent;
    case Mark::bad:
        return Lab::Ui::danger;
    case Mark::none:
        return Lab::Ui::muted;
    default:
        return Lab::Ui::difference;
    }
}
void heading(const char *text)
{
    Spacing();
    TextColored(Lab::Ui::accent, "%s", text);
}
void colored_wrapped(const ImVec4 &value, const string &text)
{
    PushStyleColor(ImGuiCol_Text, value);
    TextWrapped("%s", text.c_str());
    PopStyleColor();
}
template <size_t Size> void copy_text(array<char, Size> &target, const string &text)
{
    target.fill(0);
    memcpy(target.data(), text.data(), min(text.size(), Size - 1));
}
} // namespace
MainApp::MainApp(const fs::path &root)
    : m_catalog(root), m_journal(m_catalog.root() / "feedback")
{
    if (!m_catalog.items().empty())
        select(m_catalog.items().front().id);
}
template <typename Action> void MainApp::guarded(Action action)
{
    try
    {
        action();
    }
    catch (const exception &e)
    {
        m_message = e.what();
        m_error = true;
    }
}
const Item *MainApp::selected() const
{
    for (const auto &item : m_catalog.items())
        if (item.id == m_selected)
            return &item;
    return nullptr;
}
void MainApp::select(const string &id)
{
    m_selected = id;
    m_code_open = m_image_loaded = false;
    m_code_index = 0;
    m_launched.clear();
    m_comment.fill(0);
    copy_text(m_expectation, m_journal.expectation(id).get("expectation"));
    m_steps.clear();
    if (const auto *item = selected())
        m_steps.resize(item->steps.size());
}
void MainApp::refresh()
{
    m_catalog.reload();
    m_journal.reload();
    const auto id = m_selected;
    select(selected() || m_catalog.items().empty() ? id : m_catalog.items().front().id);
}
void MainApp::start_check(const Item &item)
{
    m_checking = item.id;
    m_message.clear();
    m_check = async(launch::async, [catalog = m_catalog, item]() {
        auto record = Runner::check(catalog, item);
        record.set("console", LAB_VERSION);
        record.set("commit", catalog.build_info("commit"));
        return record;
    });
}
void MainApp::poll_check()
{
    if (!m_check.valid() || m_check.wait_for(chrono::seconds(0)) != future_status::ready)
        return;
    m_checking.clear();
    guarded([&]() {
        const auto record = m_check.get();
        m_journal.add_automatic(record);
        m_error = record.get("result") != "pass";
        m_message = m_error ? "자동 검사가 실패했습니다. 가운데에서 출력을 확인하세요."
                            : "자동 검사가 통과했습니다. 사람 확인은 아직 별개입니다.";
    });
}
void MainApp::save_expectation(const Item &item)
{
    Record record;
    record.set("time", local_time());
    record.set("item", item.id);
    record.set("expectation", m_expectation.data());
    m_journal.add_expectation(record);
    m_message = "내 예상을 저장했습니다.";
    m_error = false;
}
void MainApp::save_verdict(const Item &item, const char *verdict)
{
    if (m_catalog.fingerprint(item) != item.fingerprint)
    {
        const auto id = item.id;
        m_catalog.reload();
        select(id);
        m_message = "화면을 연 뒤 파일이 바뀌어 저장하지 않았습니다. 새 빌드로 다시 확인하세요.";
        m_error = true;
        return;
    }
    Record record;
    record.set("time", local_time());
    record.set("item", item.id);
    record.set("title", item.title);
    record.set("verdict", verdict);
    record.set("comment", m_comment.data());
    record.set("expectation", m_journal.expectation(item.id).get("expectation"));
    record.set("version", item.version);
    record.set("build", item.fingerprint);
    record.set("exe", item.run);
    record.set("exe_sha256", item.run.empty()
                                 ? ""
                                 : sha256(read_text(m_catalog.resolve(item.run))));
    record.set("launched_here", m_launched == item.id ? "yes" : "no");
    record.set("console", LAB_VERSION);
    record.set("commit", m_catalog.build_info("commit"));
    record.set("claim", item.claim);
    int same = 0;
    for (size_t i = 0; i < item.steps.size(); ++i)
    {
        const auto key = "step" + to_string(i + 1);
        record.set(key + "_action", item.steps[i].action);
        record.set(key + "_expected", item.steps[i].expected);
        record.set(key + "_result", step_results[m_steps[i].result]);
        record.set(key + "_actual",
                   m_steps[i].result == 2 ? m_steps[i].actual.data() : "");
        same += m_steps[i].result == 1;
    }
    record.set("steps_same", to_string(same) + "/" + to_string(item.steps.size()));
    m_journal.add_verdict(record);
    m_message = string("'") + verdict + "' 판정을 저장했습니다. feedback/verdicts.jsonl";
    m_error = false;
    m_comment.fill(0);
}
string MainApp::summary(const Item &item) const
{
    const auto status = m_journal.status(item);
    string text = "[Lab Console] " + item.title + " (" + item.id + ", 버전 " +
                  item.version + ")\n빌드: " + item.fingerprint.substr(0, 12) +
                  "\nAI의 주장: " + item.claim +
                  "\n자동: " + automatic_label(item, status) +
                  "\n사람: " + human_label(status) + '\n';
    const auto expectation = m_journal.expectation(item.id).get("expectation");
    text += "내 예상: " + (expectation.empty() ? "아직 적지 않음" : expectation) + '\n';
    const auto &record = status.human_record;
    if (status.human != Mark::none)
    {
        text += "의견: " + record.get("comment") + '\n';
        for (int i = 1; !record.get("step" + to_string(i) + "_action").empty(); ++i)
        {
            const auto key = "step" + to_string(i);
            text += to_string(i) + ". " + record.get(key + "_action") +
                    "\n   기대: " + record.get(key + "_expected") +
                    "\n   결과: " + record.get(key + "_result") + ' ' +
                    record.get(key + "_actual") + '\n';
        }
    }
    return text + "전체 기록: feedback/verdicts.jsonl, feedback/auto-checks.jsonl\n";
}
void MainApp::draw_list()
{
    bool modules = false;
    TextDisabled("실험");
    for (const auto &item : m_catalog.items())
    {
        if (item.is_module() && !modules)
        {
            modules = true;
            Spacing();
            TextDisabled("모듈");
        }
        PushID(item.id.c_str());
        const auto status = m_journal.status(item);
        if (Selectable(item.title.c_str(), item.id == m_selected))
        {
            m_message.clear();
            select(item.id);
        }
        Indent(12);
        if (!item.error.empty())
            TextColored(Lab::Ui::danger, "설명 파일 오류");
        else
        {
            if (status.unverified())
                TextColored(Lab::Ui::difference, "미검증");
            if (const auto stage = stage_label(item, status); !stage.empty())
                TextColored(stage == "검증됨" ? Lab::Ui::accent : Lab::Ui::muted, "%s",
                            stage.c_str());
            colored_wrapped(color(status.automatic), automatic_label(item, status));
            colored_wrapped(color(status.human), human_label(status));
        }
        Unindent(12);
        Spacing();
        PopID();
    }
    Separator();
    if (Button("목록 새로고침", ImVec2(-1, 0)))
        guarded([&]() { refresh(); });
    if (Button("기록 폴더 열기", ImVec2(-1, 0)))
        guarded([&]() {
            fs::create_directories(m_journal.directory());
            Runner::open(m_journal.directory().wstring());
        });
    if (m_journal.broken_lines())
        colored_wrapped(Lab::Ui::danger, "읽지 못한 기록 " +
                                             to_string(m_journal.broken_lines()) + "줄");
}
void MainApp::draw_detail(const Item &item, ID3D11Device *device)
{
    const auto status = m_journal.status(item);
    TextWrapped("%s", item.title.c_str());
    TextDisabled("버전 %s · 빌드 %s", item.version.empty() ? "없음" : item.version.c_str(),
                 item.fingerprint.substr(0, 12).c_str());
    heading("1. 무엇이 궁금한가");
    TextWrapped("%s", item.question.c_str());
    heading("내 예상 (실행 전에 적어 두면 비교하기 좋습니다)");
    SetNextItemWidth(-90);
    InputTextWithHint("##예상", "아직 적지 않음", m_expectation.data(),
                      m_expectation.size());
    SameLine();
    if (Button("저장", ImVec2(-1, 0)))
        guarded([&]() { save_expectation(item); });
    heading("2. 이미 알려진 설명");
    if (item.sources.empty())
        TextDisabled("출처를 아직 연결하지 않았습니다.");
    for (size_t i = 0; i < item.sources.size(); ++i)
    {
        PushID(static_cast<int>(i));
        TextWrapped("%s", item.sources[i].name.c_str());
        if (!item.sources[i].url.empty() && SmallButton("출처 열기"))
            guarded([&]() { Runner::open(from_utf8(item.sources[i].url).wstring()); });
        PopID();
    }
    heading("3. AI의 주장");
    TextWrapped("%s", item.claim.c_str());
    heading("4. 근거");
    colored_wrapped(color(status.automatic), "이 빌드: " + automatic_label(item, status));
    if (!item.tests.empty())
    {
        BeginDisabled(m_check.valid());
        if (Button(m_checking == item.id ? "검사 중..." : "자동 검사 실행"))
            start_check(item);
        EndDisabled();
    }
    if (status.automatic != Mark::none)
    {
        const auto &record = status.automatic_record;
        TextDisabled("%s", record.get("time").c_str());
        for (int i = 1; !record.get("test" + to_string(i) + "_command").empty(); ++i)
        {
            const auto key = "test" + to_string(i);
            colored_wrapped(Lab::Ui::muted, record.get(key + "_command") + "\n" +
                                                record.get(key + "_output"));
        }
    }
    if (item.evidence.empty() && item.image.empty())
        TextColored(Lab::Ui::difference, "전에 남긴 근거가 없습니다.");
    else
        TextDisabled("전에 남긴 기록 (이 빌드의 결과가 아닐 수 있음)");
    for (size_t i = 0; i < item.evidence.size(); ++i)
    {
        const auto &evidence = item.evidence[i];
        PushID(static_cast<int>(i) + 100);
        TextWrapped("[%s] %s", evidence.kind.c_str(), evidence.text.c_str());
        if (!evidence.file.empty() && SmallButton("기록 파일 위치 열기"))
            guarded([&]() {
                Runner::open(m_catalog.resolve(evidence.file).parent_path().wstring());
            });
        PopID();
    }
    if (!item.image.empty())
    {
        if (!m_image_loaded)
        {
            m_image_loaded = true;
            m_image_error.clear();
            m_image.clear();
            try
            {
                m_image.load(device, m_catalog.resolve(item.image));
            }
            catch (const exception &e)
            {
                m_image_error = e.what();
            }
        }
        if (m_image.view())
        {
            const float width = GetContentRegionAvail().x;
            ImGui::Image(reinterpret_cast<ImTextureID>(m_image.view()),
                         ImVec2(width, width * m_image.height() / m_image.width()));
        }
        else
            colored_wrapped(Lab::Ui::danger, m_image_error);
        colored_wrapped(Lab::Ui::muted, item.image_caption);
    }
    if (item.is_module())
    {
        heading("붙이는 방법");
        TextWrapped("%s", item.attach.empty() ? "아직 적지 않음" : item.attach.c_str());
        for (const auto &file : item.attach_files)
            BulletText("%s", file.c_str());
        if (!item.attach_files.empty() && Button("파일 폴더 열기"))
            guarded([&]() {
                Runner::open(
                    m_catalog.resolve(item.attach_files.front()).parent_path().wstring());
            });
    }
    if (!item.limits.empty())
    {
        heading("여기까지는 확인하지 않았습니다");
        for (const auto &limit : item.limits)
            TextWrapped("- %s", limit.c_str());
    }
    if (!item.learned.empty())
    {
        heading("재현하며 알게 된 것 (AI 정리)");
        for (const auto &learned : item.learned)
            TextWrapped("- %s", learned.c_str());
    }
    Spacing();
    if (!item.code.empty() && Button("코드 보기", ImVec2(-1, 0)))
        m_code_open = true;
}
void MainApp::draw_check(const Item &item)
{
    TextColored(Lab::Ui::accent, "5. 직접 확인");
    if (!item.run.empty())
    {
        if (Button("프로그램 실행", ImVec2(-1, 40)))
            guarded([&]() {
                Runner::launch(m_catalog.resolve(item.run));
                m_launched = item.id;
                m_message = "새 창에서 아래 순서대로 확인하세요.";
                m_error = false;
            });
        TextDisabled("%s", item.run.c_str());
    }
    else
        TextWrapped("실행할 프로그램이 없는 조각입니다.");
    for (size_t i = 0; i < item.steps.size(); ++i)
    {
        PushID(static_cast<int>(i));
        Separator();
        TextWrapped("%d) %s", static_cast<int>(i) + 1, item.steps[i].action.c_str());
        colored_wrapped(Lab::Ui::muted, "기대: " + item.steps[i].expected);
        AlignTextToFramePadding();
        TextUnformatted("실제:");
        for (const int result : {1, 2, 0})
        {
            SameLine();
            RadioButton(step_results[result], &m_steps[i].result, result);
        }
        if (m_steps[i].result == 2)
        {
            SetNextItemWidth(-1);
            InputTextWithHint("##실제", "무엇이 보였나요?", m_steps[i].actual.data(),
                              m_steps[i].actual.size());
        }
        PopID();
    }
    Separator();
    heading("내 판정");
    SetNextItemWidth(-1);
    InputTextWithHint("##의견", "한 줄 의견: 예상과 달랐던 점, 알게 된 것",
                      m_comment.data(), m_comment.size());
    const float width =
        (GetContentRegionAvail().x - GetStyle().ItemSpacing.x * 2) / 3;
    for (const char *verdict : {"맞음", "이상함", "모르겠음"})
    {
        if (strcmp(verdict, "맞음"))
            SameLine();
        if (Button(verdict, ImVec2(width, 40)))
            guarded([&]() { save_verdict(item, verdict); });
    }
    if (!m_message.empty())
        colored_wrapped(m_error ? Lab::Ui::danger : Lab::Ui::accent, m_message);
    const auto records = m_journal.verdicts(item.id);
    heading("지난 판정");
    if (records.empty())
        TextDisabled("아직 없습니다.");
    for (size_t i = records.size(); i-- > 0 && records.size() - i <= 5;)
    {
        const auto &record = records[i];
        const bool current = record.get("build") == item.fingerprint;
        colored_wrapped(current ? Lab::Ui::text : Lab::Ui::muted,
                        record.get("verdict") + " · 단계 " + record.get("steps_same") +
                            " 같음 · " + (current ? "이 빌드" : "이전 빌드") + "\n" +
                            record.get("time") + "\n" + record.get("comment"));
    }
    if (Button("AI에게 줄 요약 복사", ImVec2(-1, 0)))
    {
        SetClipboardText(summary(item).c_str());
        m_message = "요약을 복사했습니다.";
        m_error = false;
    }
}
void MainApp::draw_code(const Item &item)
{
    if (Button("설명으로 돌아가기"))
        m_code_open = false;
    SameLine();
    m_code_index = clamp(m_code_index, 0, static_cast<int>(item.code.size()) - 1);
    const auto &code = item.code[m_code_index];
    SetNextItemWidth(-120);
    if (BeginCombo("##코드", code.title.c_str()))
    {
        for (size_t i = 0; i < item.code.size(); ++i)
            if (Selectable(item.code[i].title.c_str(),
                           m_code_index == static_cast<int>(i)))
                m_code_index = static_cast<int>(i);
        EndCombo();
    }
    SameLine();
    if (Button("코드 복사", ImVec2(-1, 0)))
        SetClipboardText(code.body.c_str());
    TextDisabled("%s : %d", code.file.c_str(), code.first_line);
    if (!code.error.empty())
    {
        colored_wrapped(Lab::Ui::danger, code.error);
        return;
    }
    BeginChild("본문", ImVec2(0, 0), ImGuiChildFlags_Borders,
               ImGuiWindowFlags_HorizontalScrollbar);
    int line = code.first_line;
    for (size_t begin = 0; begin < code.body.size();)
    {
        const auto end = min(code.body.find('\n', begin), code.body.size());
        const auto text = code.body.substr(begin, end - begin);
        const bool focus =
            !code.focus.empty() && text.find(code.focus) != string::npos;
        TextColored(Lab::Ui::muted, "%4d", line++);
        SameLine();
        PushStyleColor(ImGuiCol_Text, focus ? Lab::Ui::difference : Lab::Ui::text);
        TextUnformatted(text.c_str());
        PopStyleColor();
        begin = end + 1;
    }
    EndChild();
}
void MainApp::draw(ID3D11Device *device, float scale)
{
    poll_check();
    Lab::Ui::begin("Lab Console " LAB_VERSION,
                   "AI가 만든 결과를 직접 실행해 보고 판정을 남기는 곳입니다. "
                   "자동 검사 통과와 사람 확인은 따로 표시합니다.");
    BeginChild("목록", ImVec2(235 * scale, 0), ImGuiChildFlags_Borders);
    draw_list();
    EndChild();
    SameLine();
    // 새로고침이 목록을 바꿀 수 있으므로 그린 뒤에 다시 찾는다. 복사본은 저장 중 재로드에도 안전하다.
    const auto *found = selected();
    if (!found)
        TextUnformatted("items 폴더에 설명 파일을 추가하면 여기에 나타납니다.");
    else if (const Item item = *found; !item.error.empty())
    {
        BeginChild("오류");
        colored_wrapped(Lab::Ui::danger, "items/" + item.id + ".txt: " + item.error);
        EndChild();
    }
    else if (m_code_open)
    {
        BeginChild("코드");
        draw_code(item);
        EndChild();
    }
    else
    {
        PushID(item.id.c_str());
        const float width = (GetContentRegionAvail().x - GetStyle().ItemSpacing.x) / 2;
        BeginChild("설명", ImVec2(width, 0), ImGuiChildFlags_Borders);
        draw_detail(item, device);
        EndChild();
        SameLine();
        BeginChild("확인", ImVec2(0, 0), ImGuiChildFlags_Borders);
        draw_check(item);
        EndChild();
        PopID();
    }
    Lab::Ui::end();
}
int MainApp::run()
{
    Lab::Window window;
    const int result = window.run(
        L"Lab Console " LAB_VERSION_WIDE,
        [&](ID3D11Device *device, ID3D11DeviceContext *) { draw(device, window.scale()); });
    m_image.clear();
    return result;
}
} // namespace LabConsole
