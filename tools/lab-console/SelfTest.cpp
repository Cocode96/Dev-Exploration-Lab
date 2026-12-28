#include "SelfTest.h"
#include "Catalog.h"
#include "Records.h"
#include "Runner.h"
#include "define_version.h"
#include <Windows.h>
#include <fstream>
#include <stdexcept>
namespace LabConsole
{
using namespace std;
namespace fs = std::filesystem;
namespace
{
int checks = 0;
void check(bool value, const char *name)
{
    if (!value)
        throw runtime_error(string("self-test failed: ") + name);
    ++checks;
}
void write(const fs::path &file, const string &text)
{
    fs::create_directories(file.parent_path());
    ofstream out(file, ios::binary);
    out << text;
    out.close();
    if (!out)
        throw runtime_error("self-test cannot write");
}
template <typename Action> bool throws(Action action)
{
    try
    {
        action();
    }
    catch (const exception &)
    {
        return true;
    }
    return false;
}
struct Scratch
{
    fs::path path = fs::temp_directory_path() /
                    ("lab-console-test-" + to_string(GetCurrentProcessId()));
    Scratch()
    {
        if (!fs::create_directories(path))
            throw runtime_error("self-test folder already exists");
    }
    ~Scratch()
    {
        error_code ignored;
        fs::remove_all(path, ignored);
    }
};
} // namespace
string self_test(const fs::path &executable)
{
    checks = 0;
    check(sha256("abc") ==
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
          "sha256 vector");
    Record original;
    original.set("comment", "따옴표 \" 역슬래시 \\ 줄\n탭\t");
    original.set("verdict", "맞음");
    const auto line = original.encode();
    check(line.find('\n') == string::npos, "record is one line");
    check(Record::decode(line).encode() == line, "record round trip");
    check(Record::decode(R"({"a":"\uac00"})").get("a") == "가", "unicode escape");
    check(throws([]() { (void)Record::decode(R"({"a":"b")"); }), "broken record rejected");

    const Scratch scratch;
    const auto root = scratch.path / from_utf8("한글 폴더");
    write(root / "app.cpp", "int a;\nint target()\n{\n    return 1;\n}\nint next();\n");
    fs::copy_file(executable, root / "probe.exe");
    const string definition =
        "kind: experiment\ntitle: 시험\nquestion: 질문\nclaim: 주장\nrun: probe.exe\n"
        "test: probe.exe | --version | " LAB_VERSION "\n"
        "step: 누르기 | 보이기\n"
        "code: 함수 | app.cpp | int target() | int next(); | return\n";
    write(root / "items/one.txt", definition);
    write(root / "items/fragment.txt",
          "kind: module\ntitle: 조각\nquestion: 질문\nclaim: 주장\nattach_file: app.cpp\n");
    write(root / "items/bad.txt", "kind: experiment\nwrong\n");
    write(root / "items/outside.txt",
          "kind: experiment\nquestion: 질문\nclaim: 주장\nrun: ../../cmd.exe\n");
    Catalog catalog(root);
    check(catalog.items().size() == 4, "one file adds one item");
    const auto find = [](const Catalog &from, const string &id) {
        for (const auto &item : from.items())
            if (item.id == id)
                return item;
        throw runtime_error("self-test item missing");
    };
    const auto one = find(catalog, "one");
    check(one.error.empty() && one.built, "valid item");
    check(one.code[0].first_line == 2 &&
              one.code[0].body == "int target()\n{\n    return 1;\n}\n",
          "code range");
    check(!find(catalog, "bad").error.empty(), "bad item reports error");
    check(!find(catalog, "outside").error.empty(), "outside executable rejected");
    check(throws([&]() { (void)catalog.resolve("C:/Windows/System32/cmd.exe"); }),
          "absolute path rejected");

    Journal journal(root / "feedback");
    check(journal.status(one).unverified(), "no record is unverified");
    const auto fragment = find(catalog, "fragment");
    check(stage_label(fragment, journal.status(fragment)) == "조각", "fragment stage");
    auto automatic = Runner::check(catalog, one);
    check(automatic.get("result") == "pass", "test runner pass");
    journal.add_automatic(automatic);
    auto status = journal.status(one);
    check(status.automatic == Mark::good && status.human == Mark::none,
          "automatic pass is not human confirmation");
    auto wrong = one;
    wrong.tests[0].expect = "not in output";
    check(Runner::check(catalog, wrong).get("result") == "fail", "missing output fails");
    wrong.tests[0] = {"probe.exe", "--unknown", ""};
    check(Runner::check(catalog, wrong).get("result") == "fail", "exit code fails");

    Record verdict;
    verdict.set("item", "one");
    verdict.set("build", one.fingerprint);
    verdict.set("verdict", "이상함");
    verdict.set("comment", "한 줄 의견");
    journal.add_verdict(verdict);
    Journal restarted(root / "feedback");
    status = restarted.status(one);
    check(status.human == Mark::bad && status.human_record.get("comment") == "한 줄 의견",
          "verdict survives restart");

    write(root / "app.cpp", read_text(root / "app.cpp") + "// changed\n");
    catalog.reload();
    const auto changed = find(catalog, "one");
    status = restarted.status(changed);
    check(changed.fingerprint != one.fingerprint && status.human == Mark::stale &&
              status.automatic == Mark::stale && status.unverified(),
          "changed build needs a new check");
    write(root / "app.cpp", "int a;\nint target()\n{\n    return 1;\n}\nint next();\n");
    write(root / "items/one.txt", definition + "claim: 바뀐 주장\n");
    catalog.reload();
    check(restarted.status(find(catalog, "one")).human == Mark::stale,
          "changed claim needs a new check");

    {
        ofstream out(root / "feedback/verdicts.jsonl", ios::binary | ios::app);
        out << "{\"item\":\"one\"";
    }
    restarted.reload();
    check(restarted.broken_lines() == 1 && restarted.verdicts("one").size() == 1,
          "broken line keeps valid records");
    restarted.add_verdict(verdict);
    restarted.reload();
    check(restarted.verdicts("one").size() == 2, "append after broken line");
    return "PASS: " + to_string(checks) + " checks";
}
} // namespace LabConsole
